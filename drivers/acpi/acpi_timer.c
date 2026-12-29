#include <acpi/acpi.h>
#include <acpi/acpi_timer.h>
#include <apic.h>
#include <arch.h>
#include <idt.h>
#include <io.h>
#include <kernel/kstate.h>
#include <mem/pmm.h>
#include <page.h>
#include <pio.h>

#define MMIO_ADDRESS (1 << 0)
#define COUNTER_32BIT (1 << 1)
struct {
	// Use this if `MMIO_ADDRESS` is set in flags.
	uint32_t *mmio_address;

	// Use this if `MMIO_ADDRESS` is not set in flags.
	uint16_t port;

	uint32_t flags;
} timer_state;

/*
 * Initialization for the ACPI timer. Returns true if initialization succeeded, false otherwise.
 */
bool acpi_timer_init(void) {
	const struct acpi_fadt *fadt = kstate.acpi_tables.fadt;
	if (fadt == 0)
		return false;

	if (fadt->pm_timer_length != 4)
		return false;

	// Decide whether to use MMIO or system ports.
	if (fadt->header.revision >= 2 && fadt->x_pm_timer_block.address != 0) {
		if (fadt->x_pm_timer_block.address_space == GAS_ADDRESS_SPACE_SYSTEM_MEMORY) {
			void *mmio_address = phys_to_virt(fadt->x_pm_timer_block.address);
			arch_map_kernel((uintptr_t)mmio_address, fadt->x_pm_timer_block.address, PAGE_SIZE, VM_WRITE);
			timer_state.mmio_address = mmio_address;
			timer_state.flags |= MMIO_ADDRESS;
		} else {
			timer_state.port = fadt->x_pm_timer_block.address;
		}
	} else {
		timer_state.port = fadt->pm_timer_block;
	}

	return true;
}

/*
 * Read the counter value.
 */
uint32_t acpi_timer_read_counter(void) {
	uint32_t counter;
	if (timer_state.flags & MMIO_ADDRESS)
		counter = *timer_state.mmio_address;
	else
		counter = port_dword_in(timer_state.port);

	return counter;
}
