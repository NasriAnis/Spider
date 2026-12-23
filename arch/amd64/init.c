#include "boot/limine.h"
#include <apic.h>
#include <arch.h>
#include <gdt.h>
#include <idt.h>
#include <io.h>
#include <isr.h>
#include <kernel/kernel.h>
#include <kernel/kstate.h>
#include <msr.h>
#include <paging.h>
#include <pic.h>
#include <pio.h>
#include <ps2_keyboard.h>
#include <tss.h>

#include <tests/test.h>

#define IA32_APIC_BASE_MSR 0x1B
void disable_lapic_and_enable_pic(void) {
	/* Clear Bit 11 of IA32_APIC_BASE MSR to disable Local APIC hardware */
	uint64_t apic_base = rdmsr(IA32_APIC_BASE_MSR);
	apic_base &= ~(1ULL << 11);
	wrmsr(IA32_APIC_BASE_MSR, apic_base);

	/* Force IMCR to legacy 8259 PIC mode via ports 0x22 / 0x23 */
	port_byte_out(0x22, 0x70);
	port_byte_out(0x23, 0x00);
}

void init_arch(void) {
	// First, so messages can go to serial when there is no display
	serial_init();

	limine_parse_responses();
	putsnl("[ok] Parse Limine tables successfully");

	init_gdt();
	init_tss();
	putsnl("[ok] Init GDT and TSS successfully");

	/*
	 * TODO_LAPIC: [LAPIC_DISABLE_HACK]
	 * Limine boots with the Local APIC globally enabled by default. This routes legacy
	 * 8259 PIC signals to LAPIC LINT0 (which is masked), preventing IRQs like IRQ1
	 * (Keyboard) from reaching the CPU core.
	 *
	 * We temporarily power down the LAPIC and route signals to legacy PIC mode here.
	 * REMOVE / REVISIT THIS FUNCTION when implementing modern APIC / IOAPIC support!
	 */
	disable_lapic_and_enable_pic();

	// initialize IDT table
	// with default CPU interrupts
	init_idt();
	// TODO #4: Fall back to PIC when APIC is not available.
	pic_init();
	apic_init(); // @TODO: This does nothing, but is useful for debugging. Don't apic_init and pic_init; choose one of them.
	cpu_interrupts_setup();

	// init interupts for the keyboard
	ps2_keyboard_init();

	/* Drain any stale PS/2 bytes before enabling interrupts */
	while (port_byte_in(PS2_STATUS_PORT) & 1) {
		port_byte_in(PS2_DATA_PORT);
	}

	__asm__ volatile("sti");
	putsnl("[ok] Init IDT tables successfully");
}

void arch_init_paging(void) {
	setup_kernel_paging();
	reclaim_limine_memory();

	TEST_RUN(user_paging);
	TEST_RUN(page_table_refill);
}
