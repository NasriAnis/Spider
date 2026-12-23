#include <arch.h>

void arch_irq_enable(void) {
	__asm__ volatile("sti");
}

void arch_irq_disable(void) {
	__asm__ volatile("cli");
}

void arch_wait_for_interrupt(void) {
	// sti is delayed by one instruction, so an interrupt can't fire before hlt
	__asm__ volatile("sti; hlt; cli");
}
