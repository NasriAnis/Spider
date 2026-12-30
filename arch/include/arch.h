#ifndef ARCH_H
#define ARCH_H

#include <int.h>

/*
 * Interface implemented by each architecture. Code outside of arch/ must not
 * include architecture headers directly.
 */

void init_arch(void);
void arch_init_paging(void);
void arch_init_interrupts(void);

/* Interrupts */
void arch_irq_enable(void);
void arch_irq_disable(void);

/*
 * Halt the CPU until the next interrupt.
 * Must be called with interrupts disabled, and returns with them disabled.
 */
void arch_wait_for_interrupt(void);

/* Kernel mappings, read-only and non-executable by default */
#define VM_WRITE (1u << 0)
#define VM_EXEC (1u << 1)

void arch_map_kernel(uintptr_t virt, uintptr_t phys, size_t len, uint32_t flags);

/* Serial port */
void serial_init(void);
void serial_putc(char c);
void serial_puts(const char *s);

#endif /* ARCH_H */
