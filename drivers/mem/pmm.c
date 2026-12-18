#include "pmm.h"
#include <int.h>
#include <kernel/kernel.h>
#include <page.h>

// helper struct for physical address
// localisation in the bitmap
struct bitmap_loc {
	uint64_t row;
	uint64_t col;
};

static struct pmm_bitmap *pmm_bitmap;

static struct bitmap_loc get_bitmap_addr(uintptr_t phys_addr) {
	uint64_t frame_index = phys_addr / PMM_PAGE_SIZE;
	struct bitmap_loc loc = {
		.row = frame_index / BITS_PER_BITMAP_ROW,
		.col = frame_index % BITS_PER_BITMAP_ROW,
	};
	return loc;
}

static uintptr_t get_physical_addr(uint64_t row, uint64_t col) {
	return ((row * BITS_PER_BITMAP_ROW) + col) * PMM_PAGE_SIZE;
}

static uint32_t get_pmm_bit(uint64_t row, uint64_t col) {
	return (pmm_bitmap->data[row] >> col) & 0b1;
}

static void fill_bitmap(uint64_t len, uintptr_t phys_addr, uint8_t value) {
	for (uint64_t current = phys_addr; current < phys_addr + len; current += PMM_PAGE_SIZE) {
		struct bitmap_loc loc = get_bitmap_addr(current);

		if (value == 0) {
			pmm_bitmap->data[loc.row] &= ~(1u << loc.col);
		} else {
			pmm_bitmap->data[loc.row] |= (1u << loc.col);
		}
	}
}

static void init_bitmap(uintptr_t end_addr) {
	uint64_t total_frames = (end_addr + PMM_PAGE_SIZE - 1) / PMM_PAGE_SIZE;
	uint64_t bitmap_bytes = (total_frames + 7) / 8;
	uint64_t required_bytes = sizeof(struct pmm_bitmap) + bitmap_bytes;

	uintptr_t bitmap_phys_addr = 0;

	// Find a usable physical RAM block large enough for the bitmap
	for (uint32_t i = 0; i < kstate.memmap.regions_number; i++) {
		// Page 0 is reserved, see pmm_init_regions()
		if (kstate.memmap.region[i].base == 0)
			continue;

		if (kstate.memmap.region[i].length >= required_bytes && kstate.memmap.region[i].type == MEMMAP_USABLE) {
			bitmap_phys_addr = kstate.memmap.region[i].base;
			break;
		}
	}

	// this is a fatal error if we cannot allocate space for the bitmap
	if (bitmap_phys_addr == 0) {
		PANIC("FAILED TO LOCATE PHYSICAL MEMORY FOR THE BITMAP");
		return; // Failed to locate physical memory for bitmap
	}

	// Map physical RAM address to kernel virtual space via HHDM
	pmm_bitmap = (struct pmm_bitmap *)phys_to_virt(bitmap_phys_addr);
	pmm_bitmap->data = (uint8_t *)pmm_bitmap + sizeof(struct pmm_bitmap);
	pmm_bitmap->max_rows = (bitmap_bytes + (BITS_PER_BITMAP_ROW / 8) - 1) / (BITS_PER_BITMAP_ROW / 8);

	// Initialize all frames as allocated (1 = used)
	for (uint64_t i = 0; i < pmm_bitmap->max_rows; i++) {
		pmm_bitmap->data[i] = 0xFF;
	}
}

/*
 * Public Physical memory managment fonctions
 */
void pmm_init_regions(void) {
	init_bitmap(kstate.memmap.highest_address);

	// 1. Mark reported usable RAM regions as free (0)
	uint32_t entries = kstate.memmap.regions_number;
	for (uint32_t i = 0; i < entries; i++) {
		if (kstate.memmap.region[i].type == MEMMAP_USABLE) {
			fill_bitmap(kstate.memmap.region[i].length, kstate.memmap.region[i].base, 0);
		} else {
			fill_bitmap(kstate.memmap.region[i].length, kstate.memmap.region[i].base, 1);
		}
	}

	// 2. Protect page 0 (NULL pointer trap)
	fill_bitmap(PMM_PAGE_SIZE, 0, 1);

	// 3. Protect kernel physical memory range
	uintptr_t kstart_phys = kstate.kernel_physical_base;
	uintptr_t kend_phys = kstate.kernel_physical_end;
	fill_bitmap(kend_phys - kstart_phys, kstart_phys, 1);

	// 4. Protect bitmap's own physical memory region
	uintptr_t bitmap_phys = virt_to_phys(pmm_bitmap);
	uint64_t bitmap_size = sizeof(struct pmm_bitmap) + (pmm_bitmap->max_rows * (BITS_PER_BITMAP_ROW / 8));
	fill_bitmap(bitmap_size, bitmap_phys, 1);
}

uintptr_t pmm_alloc(uint32_t size) {
	uint32_t pages = (size + PMM_PAGE_SIZE - 1) / PMM_PAGE_SIZE;
	if (pages == 0)
		return 0;

	uint64_t total = pmm_bitmap->max_rows * BITS_PER_BITMAP_ROW;
	uint64_t run = 0, start = 0;

	for (uint64_t i = 0; i < total; i++) {
		uint64_t row = i / BITS_PER_BITMAP_ROW;
		uint64_t col = i % BITS_PER_BITMAP_ROW;

		if (get_pmm_bit(row, col) == 0) {
			if (run == 0)
				start = i;
			if (++run == pages) {
				uintptr_t phys_addr = get_physical_addr(start / BITS_PER_BITMAP_ROW, start % BITS_PER_BITMAP_ROW);
				fill_bitmap((uint64_t)pages * PMM_PAGE_SIZE, phys_addr, 1);
				return phys_addr;
			}
		} else {
			run = 0;
		}
	}
	return 0; // Out of memory
}

void pmm_free(uintptr_t pointer, uint64_t size) {
	fill_bitmap(size, pointer, 0);
}

// Initialize the memory mapped structure to save the mmap of the device
void fill_memmap_struct(uintptr_t addr, uint64_t len, uint64_t type) {
	uint32_t idx = kstate.memmap.regions_number;

	if (idx >= MEMMAP_MAX)
		PANIC("Too many memory map regions (max %d)", MEMMAP_MAX);

	kstate.memmap.region[idx].base = addr;
	kstate.memmap.region[idx].length = len;
	kstate.memmap.region[idx].type = type;
	kstate.memmap.regions_number++;

	if (kstate.memmap.highest_address < (addr + len)) {
		kstate.memmap.highest_address = addr + len;
	}
}
