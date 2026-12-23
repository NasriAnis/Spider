#ifndef PAGING_H
#define PAGING_H

#include <int.h>

// PML4 flags
#define PML4_P (0b1 << 0)
#define PML4_RW (0b1 << 1)
#define PML4_US (0b1 << 2)
#define PML4_PWT (0b1 << 3)
#define PML4_PCD (0b1 << 4)
#define PML4_PDPT(addr) (addr << 12)
#define PTE_US (1ull << 2)

#define PTE_P (1ull << 0)
#define PTE_RW (1ull << 1)
#define PTE_NX (1ull << 63)
#define PTE_ADDR 0x000FFFFFFFFFF000ull

// #define CR4_PCID  1
// #define CR4_LA57  0
// #define CR0_PG    1
// #define EFER_LME  1

void setup_kernel_paging(void);

// Address space setup helper functions
uint64_t *as_create(void);
void as_map_user(uint64_t *pml4, uint64_t virt, uint64_t len, uint64_t flags);
uint64_t as_virt_to_phys(uint64_t *pml4, uint64_t virt);

void vmm_map_range(uint64_t *pml4_virt_addr, uint64_t virt, uint64_t phys, uint64_t len, uint64_t flags);

static inline void load_cr3(void *cr3_value) {
	asm volatile("mov %0, %%cr3" ::"r"((uint64_t)cr3_value) : "memory");
}

// Address that caused the last page fault
static inline uint64_t read_cr2(void) {
	uint64_t cr2;
	asm volatile("mov %%cr2, %0" : "=r"(cr2));
	return cr2;
}

static inline uint64_t read_cr3(void) {
	uint64_t cr3;
	asm volatile("mov %%cr3, %0" : "=r"(cr3));
	return cr3;
}

#endif /* PAGING_H */
