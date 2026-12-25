#include <apic.h>
#include <asm_instructions.h>
#include <drivers/acpi/acpi.h>
#include <drivers/mem/pmm.h>
#include <io.h>
#include <kernel/kernel.h>
#include <kernel/kstate.h>
#include <paging.h>
#include <pic.h>

#define ENABLED (1 << 0)
#define CAN_ENABLE (1 << 1)
#define LINT0_ACTIVE (1 << 2)
#define LINT1_ACTIVE (1 << 3)

struct apic_init_info {
	uint64_t mmio_phys_base;
	uint32_t lint0_lvt;
	uint32_t lint1_lvt;
	uint32_t flags;
};

void apic_init(void) {
	// Support for APIC is checked externally, so that we can cleanly fall back to the PIC if the APIC is not available.

	//
	// 1. Disable the PIC.
	//
	pic_disable();

	//
	// 2. Parse MADT for information relevant to initialization.
	//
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
			if (local_apic->flags & ACPI_MADT_LOCAL_APIC_ENABLED)
				init_info.flags |= ENABLED;
			if (local_apic->flags & ACPI_MADT_LOCAL_APIC_ONLINE_CAPABLE)
				init_info.flags |= CAN_ENABLE;
		} break;

		case ACPI_MADT_ENTRY_IO_APIC: {
			const struct acpi_madt_entry_io_apic *io_apic = (const struct acpi_madt_entry_io_apic *)iterator.entry;
			(void)io_apic;
		} break;

		case ACPI_MADT_ENTRY_IO_APIC_ISO: {
			const struct acpi_madt_entry_io_apic_iso *io_apic_iso = (const struct acpi_madt_entry_io_apic_iso *)iterator.entry;
			(void)io_apic_iso;
			// @TODO: Set the redirection entry to map GSI -> IRQ correctly.
		} break;

		case ACPI_MADT_ENTRY_IO_APIC_NMI_SOURCE:
			// @TODO: Somehow account for I/O APIC NMI <-> GSI relationships here.
			break;

		case ACPI_MADT_ENTRY_LOCAL_APIC_NMI: {
			const struct acpi_madt_entry_local_apic_nmi *local_apic_nmi = (const struct acpi_madt_entry_local_apic_nmi *)iterator.entry;
			if (local_apic_nmi->lint == 0) {
				init_info.lint0_lvt = APIC_LVT_DELIVERY_MODE_NMI;
				init_info.flags |= LINT0_ACTIVE;
			}
			if (local_apic_nmi->lint == 1) {
				init_info.lint1_lvt = APIC_LVT_DELIVERY_MODE_NMI;
				init_info.flags |= LINT1_ACTIVE;
			}
			// @TODO: Set local APIC LINT0 and LINT1 LVT entries that are not NMI.
		} break;

		case ACPI_MADT_ENTRY_LOCAL_APIC_ADDRESS_OVERRIDE: {
			const struct acpi_madt_entry_local_apic_address_override *address_override = (const struct acpi_madt_entry_local_apic_address_override *)iterator.entry;
			init_info.mmio_phys_base = address_override->local_apic_phys;
		} break;

		case ACPI_MADT_ENTRY_LOCAL_X2APIC:
			// @TODO: Use this when enabling the x2APIC.
			break;
		}
	}

	//
	// 3. Map the MMIO regions for this local APIC into the page tables.
	//
	void *mmio_virt_base = phys_to_virt(init_info.mmio_phys_base);
	vmm_map_page(kstate.kernel_pml4, (uint64_t)mmio_virt_base, init_info.mmio_phys_base, PTE_RW | PTE_NX);

	// @TODO: Enable x2APIC if possible. Some CPUs will automatically enable x2APIC and not allow
	// us to disable it again.

	//
	// 4. Enable the local APIC.
	//
	if (!(init_info.flags & ENABLED) && (init_info.flags & CAN_ENABLE)) {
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
		apic_write_register32(mmio_virt_base, APIC_LOCAL_SPURIOUS_INTERRUPT, (1 << 8) | 0xFF);

		init_info.flags |= ENABLED;
	}

	//
	// 5. Initialize the local APIC LVTs
	//
	if (init_info.flags & LINT0_ACTIVE)
		apic_write_register32(mmio_virt_base, APIC_LOCAL_LVT_LINT0, init_info.lint0_lvt);
	else {
		uint32_t lint0_lvt = apic_read_register32(mmio_virt_base, APIC_LOCAL_LVT_LINT0);
		apic_write_register32(mmio_virt_base, APIC_LOCAL_LVT_LINT0, lint0_lvt | APIC_LVT_MASK);
	}

	if (init_info.flags & LINT1_ACTIVE)
		apic_write_register32(mmio_virt_base, APIC_LOCAL_LVT_LINT1, init_info.lint1_lvt);
	else {
		uint32_t lint1_lvt = apic_read_register32(mmio_virt_base, APIC_LOCAL_LVT_LINT1);
		apic_write_register32(mmio_virt_base, APIC_LOCAL_LVT_LINT1, lint1_lvt | APIC_LVT_MASK);
	}
	// @TODO: The other LVTs.
}

uint32_t apic_read_register32(void *mmio_base, uint32_t reg_offset) {
	volatile uint32_t *reg = mmio_base + reg_offset;
	return *reg;
}

void apic_write_register32(void *mmio_base, uint32_t reg_offset, uint32_t value) {
	volatile uint32_t *reg = mmio_base + reg_offset;
	*reg = value;
}
