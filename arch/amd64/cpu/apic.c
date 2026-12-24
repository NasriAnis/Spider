#include <apic.h>
#include <asm_instructions.h>
#include <drivers/acpi/acpi.h>
#include <drivers/mem/pmm.h>
#include <io.h>
#include <kernel/kernel.h>
#include <kernel/kstate.h>
#include <paging.h>
#include <pic.h>

struct apic_init_info {
	bool enabled;
	bool can_enable;
	uint64_t mmio_phys_base;
};

void apic_init(void) {
	// Support for APIC is checked externally, so that we can cleanly fall back to the PIC if the APIC is not available.
	// 1. Disable the PIC.
	pic_disable();

	// 2. Parse MADT for information relevant to initialization.
	struct apic_init_info init_info = {0};

	const struct acpi_madt *madt = kstate.acpi_tables.madt;
	if (madt == 0)
		PANIC("MADT is not available!");

	init_info.mmio_phys_base = (uint64_t)madt->local_apic_address;

	struct acpi_madt_entry_iterator iterator = acpi_make_madt_entry_iterator(madt);
	while (acpi_madt_entry_iterator_next(&iterator)) {
		switch (iterator.entry->type) {
		case ACPI_MADT_ENTRY_LOCAL_APIC: {
			const struct acpi_madt_entry_local_apic *local_apic = (const struct acpi_madt_entry_local_apic *)iterator.entry;

			// @Hack @Correctness: Technically we should only try to enable the local APIC in this entry if
			// `local_apic->acpi_processor_id` matches the ID of the processor running this code. However,
			// we only have one processor right now so we know this local APIC is the right one.
			//
			// @TODO: Revisit this when we use MP.
			init_info.enabled = ((local_apic->flags & ACPI_MADT_LOCAL_APIC_ENABLED) != 0);
			init_info.can_enable = ((local_apic->flags & ACPI_MADT_LOCAL_APIC_ONLINE_CAPABLE) != 0);
		} break;

		case ACPI_MADT_ENTRY_IO_APIC: {
			const struct acpi_madt_entry_io_apic *io_apic = (const struct acpi_madt_entry_io_apic *)iterator.entry;
			(void)io_apic;
		} break;

		case ACPI_MADT_ENTRY_IO_APIC_ISO: {
			const struct acpi_madt_entry_io_apic_iso *io_apic_iso = (const struct acpi_madt_entry_io_apic_iso *)iterator.entry;
			(void)io_apic_iso;
			// @TODO: Somehow account for IRQ <-> GSI relationships here.
		} break;

			// @TODO
		case ACPI_MADT_ENTRY_IO_APIC_NMI_SOURCE:
			// @TODO: Somehow account for I/O APIC NMI <-> GSI relationships here.
			break;

		case ACPI_MADT_ENTRY_LOCAL_APIC_NMI: {
			// @TODO: Set local APIC LINT# LVT entries.
			const struct acpi_madt_entry_local_apic_nmi *local_apic_nmi = (const struct acpi_madt_entry_local_apic_nmi *)iterator.entry;
			(void)local_apic_nmi;
		} break;

			// @TODO
		case ACPI_MADT_ENTRY_LOCAL_APIC_ADDRESS_OVERRIDE:
			// @TODO: If present, override the address of the local APIC.
			break;
		case ACPI_MADT_ENTRY_LOCAL_X2APIC:
			break;
		}
	}

	printf("APIC Info:\n");
	printf("    enabled: %d\n", init_info.enabled);
	printf("    can_enable: %d\n", init_info.can_enable);
	printf("    mmio_phys_base: %p\n", init_info.mmio_phys_base);

	// 2. Map the MMIO regions for this local APIC into the page tables.
	void *mmio_virt_base = phys_to_virt(init_info.mmio_phys_base);
	vmm_map_page(kstate.kernel_pml4, (uint64_t)mmio_virt_base, init_info.mmio_phys_base, PTE_RW | PTE_NX);

	// @TODO: Enable x2APIC if possible. Some CPUs will automatically enable x2APIC and not allow
	// us to disable it again.

	// @Temporary: A sanity check to make sure we can read from APIC MMIO.
	uint32_t id_register = apic_read_register(mmio_virt_base + APIC_LOCAL_ID_REG_OFFSET);
	printf("The Local APIC ID is %d\n", id_register >> 24);

	// 2. Enable the local APIC.
	if (!init_info.enabled && init_info.can_enable) {
		// According to the Intel manual, enabling can be done either by setting bit 11 of the
		// IA32_APIC_BASE MSR, or by setting the enable/disable flag in the local APIC's spurious
		// interrupt register. Do both just to be safe.

		// @Audit: Make sure these methods of enabling don't interact with each other in weird ways
		// on real hardware.

		// Method 1: Set IA32_APIC_BASE MSR bit 11.
		uint64_t apic_base_msr_value = rdmsr(IA32_APIC_BASE_MSR);
		apic_base_msr_value |= (1 << 11);
		wrmsr(IA32_APIC_BASE_MSR, apic_base_msr_value);

		// Method 2: Set bit 8 in the spurious interrupt register. While we're at it, we'll also set the
		// spurious interrupt vector to 0xFF.
		apic_write_register(mmio_virt_base + APIC_LOCAL_SPURIOUS_INTERRUPT_REG_OFFSET, (1 << 8) | 0xFF);

		init_info.enabled = true;
	}
}

uint32_t apic_read_register(uint32_t *register_address) {
	return *register_address;
}

void apic_write_register(uint32_t *register_address, uint32_t value) {
	*register_address = value;
}
