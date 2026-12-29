#include <arch.h>
#include <drivers/mem/pmm.h>
#include <int.h>
#include <kernel/kernel.h>
#include <mem.h>
#include <page.h>
#include <paging.h>

extern char __limine_start[], __limine_end[];
extern char __text_start[], __text_end[];
extern char __rodata_start[], __rodata_end[];
extern char __data_start[], __data_end[]; // includes .bss

static uint64_t *kernel_pml4; // HHDM address

/*
 * Memory and associated data that `alloc_table()` will use as a bump allocator.
 *
 * This structure is initialized in `init_preallocated_memory()`.
 */
static struct {
	void *base;
	uint64_t size;
	void *next_free;
} preallocated_memory_for_page_tables;

// Size of a refill once the preallocated memory is used up
#define TABLE_POOL_REFILL (64 * PAGE_SIZE)

static int refill_table_pool(uint64_t size) {
	uintptr_t phys = pmm_alloc(size);
	if (phys == 0)
		return -1;

	preallocated_memory_for_page_tables.base = phys_to_virt(phys);
	preallocated_memory_for_page_tables.size = size;
	preallocated_memory_for_page_tables.next_free = preallocated_memory_for_page_tables.base;
	return 0;
}

/*
 * Allocate a 4096 space from the paging memory, zero it out and return
 * its physical address. Gets more memory from the PMM when there is no
 * space left, and panics if there is none.
 */
static uint64_t alloc_table(void) {
	if ((uint64_t)(preallocated_memory_for_page_tables.next_free - preallocated_memory_for_page_tables.base) >= preallocated_memory_for_page_tables.size) {
		// A single page may still be available when a full refill is not
		if (refill_table_pool(TABLE_POOL_REFILL) < 0 && refill_table_pool(PAGE_SIZE) < 0)
			PANIC("Out of memory for page tables!");
	}

	void *next = preallocated_memory_for_page_tables.next_free;
	preallocated_memory_for_page_tables.next_free += PAGE_SIZE;
	memset(next, 0, PAGE_SIZE);
	return virt_to_phys(next);
}

/*
 * Allocate a table if doesnt exist or has no present bit and ret it phys addr,
 * or just directly return the table address if it already exists
 */
static uint64_t *vmm_next_table(uint64_t *table, size_t idx, uint64_t flags) {
	if (!(table[idx] & PTE_P))
		table[idx] = alloc_table() | PTE_P | PTE_RW | (flags & PTE_US);
	;
	return (uint64_t *)phys_to_virt(table[idx] & PTE_ADDR);
}

/*
 * Return the page table that covers a virtual address, creating the missing levels
 */
static uint64_t *vmm_get_pt(uint64_t *pml4, uint64_t virt, uint64_t flags) {
	uint64_t *pdpt = vmm_next_table(pml4, (virt >> 39) & 0x1FF, flags);
	uint64_t *pd = vmm_next_table(pdpt, (virt >> 30) & 0x1FF, flags);
	return vmm_next_table(pd, (virt >> 21) & 0x1FF, flags);
}

/*
 * Map a virtual address page to a physical address
 */
static void vmm_map_page(uint64_t *pml4, uint64_t virt, uint64_t phys, uint64_t flags) {
	uint64_t *pt = vmm_get_pt(pml4, virt, flags);
	pt[(virt >> 12) & 0x1FF] = (phys & PTE_ADDR) | flags | PTE_P;
}

/*
 * Mapp the virtual address to physical address for a certin lenght
 * by page offset 4069
 */
static void vmm_map_range(uint64_t *pml4_virt_addr, uint64_t virt, uint64_t phys, uint64_t len, uint64_t flags) {
	uint64_t *pt = NULL;

	for (uint64_t off = 0; off < len; off += PAGE_SIZE) {
		size_t idx = ((virt + off) >> 12) & 0x1FF;

		// A page table covers 2 MiB, so only walk the levels when entering a new one
		if (pt == NULL || idx == 0)
			pt = vmm_get_pt(pml4_virt_addr, virt + off, flags);
		pt[idx] = ((phys + off) & PTE_ADDR) | flags | PTE_P;
	}
}

void arch_map_kernel(uintptr_t virt, uintptr_t phys, size_t len, uint32_t flags) {
	uint64_t pte_flags = 0;
	if (flags & VM_WRITE)
		pte_flags |= PTE_RW;
	if (!(flags & VM_EXEC))
		pte_flags |= PTE_NX;

	vmm_map_range(kernel_pml4, virt, phys, len, pte_flags);
}

static uint64_t *construct_pml4(uint64_t flags) {
	uint64_t *pml4_virt_addr = phys_to_virt(alloc_table());

	// upper half: each entry points to its own empty PDPT (kernel only, no US)
	for (int i = 256; i < 512; i++)
		pml4_virt_addr[i] = alloc_table() | flags;

	return pml4_virt_addr;
}

/*
 * Allocate enough memory for the page tables of the HHDM and the kernel image, and initialize the
 * `preallocated_memory_for_page_tables` structure.
 * Panics if there is not enough physical memory available.
 */
static void init_preallocated_memory() {
	// PML4 and the 256 PDPTs of the upper half, see construct_pml4()
	uint64_t tables = 1 + 256;

	for (size_t i = 0; i < kstate.memmap.regions_number; i++) {
		struct entries *region = &kstate.memmap.region[i];
		if (region->type == MEMMAP_BAD_MEMORY || region->length == 0)
			continue;

		uint64_t first = region->base;
		uint64_t last = region->base + region->length - 1;
		tables += (last >> 21) - (first >> 21) + 1; // one PT per 2 MiB
		tables += (last >> 30) - (first >> 30) + 1; // one PD per 1 GiB
	}

	// The kernel image only needs a few tables, a refill is more than enough
	if (refill_table_pool(tables * PAGE_SIZE + TABLE_POOL_REFILL) < 0)
		PANIC("Not enough memory for page tables!");
}

/*
 * setup kernel page tables
 */
void setup_kernel_paging(void) {
	// 1. Initialize preallocated paging memory.
	init_preallocated_memory();

	// 2. HHDM over the memory map
	uint64_t *pml4_virt_addr = construct_pml4(PML4_P | PML4_RW);

	for (size_t i = 0; i < kstate.memmap.regions_number; i++) {
		if (kstate.memmap.region[i].type == MEMMAP_BAD_MEMORY)
			continue;
		// base and end are physical addresses
		uint64_t base = kstate.memmap.region[i].base & ~0xFFFull;
		uint64_t end = (kstate.memmap.region[i].base + kstate.memmap.region[i].length + 0xFFF) & ~0xFFFull;
		vmm_map_range(pml4_virt_addr, (uint64_t)phys_to_virt(base), base, end - base, PTE_RW | PTE_NX);
	}

	// 2. Kernel image, per section
	// We use KPHYS because we are using the linker script fetched memory addresses
	// so to get the real physiscal address we should add to it the difference of
	// the kernel virtual and phys base
	vmm_map_range(pml4_virt_addr, (uint64_t)__limine_start, KPHYS(__limine_start),
		__limine_end - __limine_start, PTE_RW | PTE_NX); // requests (RW)
	vmm_map_range(pml4_virt_addr, (uint64_t)__text_start, KPHYS(__text_start),
		__text_end - __text_start, 0); // R+X
	vmm_map_range(pml4_virt_addr, (uint64_t)__rodata_start, KPHYS(__rodata_start),
		__rodata_end - __rodata_start, PTE_NX); // R
	vmm_map_range(pml4_virt_addr, (uint64_t)__data_start, KPHYS(__data_start),
		__data_end - __data_start, PTE_RW | PTE_NX); // RW

	// 3. Switch
	kernel_pml4 = pml4_virt_addr;
	load_cr3((void *)virt_to_phys(pml4_virt_addr));
}

/* --------------------------------------- Process paging functions -------------------------------------------- */

/*
 * For per process address space paging
 */
uint64_t *as_create(void) {
	uint64_t *pml4 = phys_to_virt(alloc_table()); // zeroed: lower half empty
	for (int i = 256; i < 512; i++)
		pml4[i] = kernel_pml4[i]; // share kernel PDPTs
	return pml4;
}

void as_map_user(uint64_t *pml4, uint64_t virt, uint64_t len, uint64_t flags) {
	for (uint64_t off = 0; off < len; off += PAGE_SIZE) {
		uint64_t phys = alloc_table(); // zeroed frame, so no data leaks
		vmm_map_page(pml4, virt + off, phys, flags | PTE_US);
	}
}

uint64_t as_virt_to_phys(uint64_t *pml4, uint64_t virt) {
	uint64_t *pdpt = phys_to_virt(pml4[(virt >> 39) & 0x1FF] & PTE_ADDR);
	uint64_t *pd = phys_to_virt(pdpt[(virt >> 30) & 0x1FF] & PTE_ADDR);
	uint64_t *pt = phys_to_virt(pd[(virt >> 21) & 0x1FF] & PTE_ADDR);
	return (pt[(virt >> 12) & 0x1FF] & PTE_ADDR) | (virt & 0xFFF);
}
