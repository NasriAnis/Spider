#ifndef KERNEL_LOGS_H
#define KERNEL_LOGS_H

#include <acpi.h>
#include <int.h>

/*
 * Difference between physical and virtual:
 * - Virtual means where does the linker script
 * says of where the kernel lives
 * - Physical is where the bootloader loaded
 * the kernel
 *
 * So a virtual address maps to a physical one
 * when paging is working
 */
typedef struct {
	uintptr_t hhdm_offset;
	uintptr_t kernel_physical_base;
	uintptr_t kernel_physical_end;
	uintptr_t kernel_virtual_base;
	uintptr_t kernel_virtual_end;

	struct acpi_tables acpi_tables;
} KernelState;

extern KernelState kstate;

#endif /* KERNEL_LOGS_H */
