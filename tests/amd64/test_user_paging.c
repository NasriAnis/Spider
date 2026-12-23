#include "../test.h"
#include <arch/amd64/include/paging.h>
#include <drivers/mem/pmm.h>
#include <page.h>

TEST(user_paging) {
	uint64_t *a = as_create();
	uint64_t *b = as_create();
	ASSERT(a != NULL && b != NULL);

	as_map_user(a, 0x400000, PAGE_SIZE, PTE_RW | PTE_NX);
	as_map_user(b, 0x400000, PAGE_SIZE, PTE_RW | PTE_NX);

	uint64_t pa = as_virt_to_phys(a, 0x400000);
	uint64_t pb = as_virt_to_phys(b, 0x400000);
	ASSERT(pa != pb); // same virtual address, different frames

	*(volatile uint32_t *)phys_to_virt(pa) = 0xAAAA;
	*(volatile uint32_t *)phys_to_virt(pb) = 0xBBBB;

	uint64_t old = read_cr3();

	load_cr3((void *)virt_to_phys(a));
	uint32_t va = *(volatile uint32_t *)0x400000;
	load_cr3((void *)virt_to_phys(b));
	uint32_t vb = *(volatile uint32_t *)0x400000;
	load_cr3((void *)old);

	ASSERT_EQ(va, 0xAAAA);
	ASSERT_EQ(vb, 0xBBBB);
}
