void test_user_paging(void) {
	uint64_t *a = as_create();
	uint64_t *b = as_create();

	as_map_user(a, 0x400000, 4096, PTE_RW | PTE_NX);
	as_map_user(b, 0x400000, 4096, PTE_RW | PTE_NX);

	uint64_t pa = as_virt_to_phys(a, 0x400000);
	uint64_t pb = as_virt_to_phys(b, 0x400000);
	// 1. same virtual address, different frames
	if (pa == pb) {
		register_log(FAILS, KERNEL, "test", "frames are shared");
		return;
	}

	// write through the HHDM, since neither space is active yet
	*(volatile uint32_t *)phys_to_virt(pa) = 0xAAAA;
	*(volatile uint32_t *)phys_to_virt(pb) = 0xBBBB;

	uint64_t old = read_cr3();

	// 2. switch to each space and read the same virtual address
	load_cr3(virt_to_phys(a));
	uint32_t va = *(volatile uint32_t *)0x400000;
	load_cr3(virt_to_phys(b));
	uint32_t vb = *(volatile uint32_t *)0x400000;
	load_cr3(old);

	if (va == 0xAAAA && vb == 0xBBBB)
		register_log(NOTICE, KERNEL, "test", "user paging ok");
	else
		register_log(FAILS, KERNEL, "test", "isolation broken");
}