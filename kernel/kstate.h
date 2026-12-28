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
	uint64_t *kernel_pml4;
	uintptr_t hhdm_offset;
	uintptr_t kernel_physical_base;
	uintptr_t kernel_physical_end;
	uintptr_t kernel_virtual_base;
	uintptr_t kernel_virtual_end;

	struct acpi_tables acpi_tables;
	struct mem_map memmap;
	struct display_driver *display;

	// TODO: Handle this differently when we have more cores.
	void *local_apic_mmio_base;
	void *io_apic_mmio_base;
} KernelState;

extern KernelState kstate;

#endif /* KERNEL_KSTATE_H */
