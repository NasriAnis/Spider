#ifndef PMM_H
#define PMM_H

#include <int.h>
#include <kernel/kstate.h>

struct pmm_bitmap {
	uint8_t *data;
	uint32_t max_rows;
};

void fill_memmap_struct(uintptr_t addr, uint64_t len, uint64_t type);

/*
 * Bitmap struct informations
 */

#define BITS_PER_BITMAP_ROW 8
#define PMM_PAGE_SIZE 4096

/*
 * Specify the size in bytes
 */
uintptr_t pmm_alloc(uint32_t size);
void pmm_free(uintptr_t pointer, uint64_t size);
void pmm_init_regions();

static inline void *phys_to_virt(uintptr_t phys) {
	return (void *)(phys + kstate.hhdm_offset);
}

static inline uintptr_t virt_to_phys(void *virt) {
	return (uintptr_t)virt - kstate.hhdm_offset;
}

#endif /* PMM_H */
