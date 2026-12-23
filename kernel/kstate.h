#ifndef KERNEL_KSTATE_H
#define KERNEL_KSTATE_H

#include <drivers/acpi/acpi.h>
#include <drivers/mem/memmap.h>
#include <int.h>

struct display_driver;

/*
 * State shared by several subsystems. Anything used by a single file
 * should be static in that file instead.
 *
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
	struct mem_map memmap;
	uint64_t *kernel_pml4; // virtual address (HHDM)
	struct display_driver *display;
} KernelState;

extern KernelState kstate;

#endif /* KERNEL_KSTATE_H */
