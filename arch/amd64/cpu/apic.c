#include <acpi/acpi_timer.h>
#include <apic.h>
#include <asm_instructions.h>
#include <drivers/acpi/acpi.h>
#include <drivers/mem/pmm.h>
#include <idt.h>
#include <io.h>
#include <kernel/kernel.h>
#include <kernel/kstate.h>
#include <paging.h>
#include <pic.h>

// TODO: Convert all interrupts to use this?
struct interrupt_frame {
	uint64_t rip;
	uint16_t cs;
	uint64_t rflags;
	uint64_t rsp;
	uint16_t ss;
};

__attribute__((interrupt)) void apic_timer_handler(struct interrupt_frame *frame) {
	(void)frame;						// Silence unused variable errors.
	printf("APIC timer interrrupt.\n"); // Temporary print to show that the timer interrupts fire every second.
	apic_send_eoi();
}

// @Incomplete: We handle spurious interrupts by just ignoring them. There is probably a
// smarter way to do this.
__attribute__((interrupt)) void spurious_handler(struct interrupt_frame *frame) {
	(void)frame;
	printf("Encountered spurious interrupt!\n");
	// Do not send an EOI to the APIC on spurious interrupts.
}

#define ENABLED (1 << 0)
#define CAN_ENABLE (1 << 1)
#define LINT0_ACTIVE (1 << 2)
#define LINT1_ACTIVE (1 << 3)
struct lapic_init_info {
	uint64_t mmio_phys_base;
	uint32_t lint0_lvt;
	uint32_t lint1_lvt;
	uint32_t flags;
	uint8_t id;
};

#define MAX_OVERRIDES 32
struct io_apic_init_info {
	uint64_t mmio_phys_base;

	const struct acpi_madt_entry_io_apic_iso *overrides[MAX_OVERRIDES];
	size_t overrides_count;

	uint8_t gsi_base;
	uint8_t id;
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
	struct lapic_init_info lapic_init_info = {0};
	struct io_apic_init_info io_apic_init_info = {0};

	const struct acpi_madt *madt = kstate.acpi_tables.madt;
	if (madt == 0)
		PANIC("MADT is not available!");

	lapic_init_info.mmio_phys_base = (uint64_t)madt->local_apic_address;

	// See :UniqueIOAPIC
	bool found_io_apic = false;

	struct acpi_madt_entry_iterator iterator = acpi_make_madt_entry_iterator(madt);
	while (acpi_madt_entry_iterator_next(&iterator)) {
		switch (iterator.entry->type) {
		case ACPI_MADT_ENTRY_LOCAL_APIC: {
			const struct acpi_madt_entry_local_apic *local_apic = (const struct acpi_madt_entry_local_apic *)iterator.entry;

			lapic_init_info.id = local_apic->apic_id;
			// @Hack @Correctness: Technically we should only try to enable the local APIC in this entry if
			// `local_apic->acpi_processor_id` matches the ID of the processor running this code. However,
			// we only have one processor right now so we know this local APIC is the right one.
			//
			// TODO: Revisit this when we use MP.
			if (local_apic->flags & ACPI_MADT_LOCAL_APIC_ENABLED)
				lapic_init_info.flags |= ENABLED;
			if (local_apic->flags & ACPI_MADT_LOCAL_APIC_ONLINE_CAPABLE)
				lapic_init_info.flags |= CAN_ENABLE;
		} break;

		case ACPI_MADT_ENTRY_IO_APIC: {
			const struct acpi_madt_entry_io_apic *io_apic = (const struct acpi_madt_entry_io_apic *)iterator.entry;
			// :UniqueIOAPIC
			// @Hack @Correctness: We assume that there is only one I/O APIC on this system.
			if (found_io_apic)
				PANIC("We do not support multiple I/O APICs!");
			found_io_apic = true;

			io_apic_init_info.gsi_base = io_apic->gsi_base;
			io_apic_init_info.mmio_phys_base = io_apic->io_apic_address;
		} break;

		case ACPI_MADT_ENTRY_IO_APIC_ISO: {
			const struct acpi_madt_entry_io_apic_iso *io_apic_iso = (const struct acpi_madt_entry_io_apic_iso *)iterator.entry;
			io_apic_init_info.overrides[io_apic_init_info.overrides_count] = io_apic_iso;
			io_apic_init_info.overrides_count++;
		} break;

		case ACPI_MADT_ENTRY_IO_APIC_NMI_SOURCE:
			// TODO: This entry does not appear in the QEMU ACPI tables, so ignore for now.
			break;

		case ACPI_MADT_ENTRY_LOCAL_APIC_NMI: {
			const struct acpi_madt_entry_local_apic_nmi *local_apic_nmi = (const struct acpi_madt_entry_local_apic_nmi *)iterator.entry;
			if (local_apic_nmi->lint == 0) {
				lapic_init_info.lint0_lvt = LAPIC_LVT_DELIVERY_MODE_NMI;
				lapic_init_info.flags |= LINT0_ACTIVE;
			}
			if (local_apic_nmi->lint == 1) {
				lapic_init_info.lint1_lvt = LAPIC_LVT_DELIVERY_MODE_NMI;
				lapic_init_info.flags |= LINT1_ACTIVE;
			}
		} break;

		case ACPI_MADT_ENTRY_LOCAL_APIC_ADDRESS_OVERRIDE: {
			const struct acpi_madt_entry_local_apic_address_override *address_override = (const struct acpi_madt_entry_local_apic_address_override *)iterator.entry;
			lapic_init_info.mmio_phys_base = address_override->local_apic_phys;
		} break;

		case ACPI_MADT_ENTRY_LOCAL_X2APIC:
			// TODO: This will be relevant when using x2APIC, which we don't do right now.
			break;
		}
	}

	//
	// 3. Map the MMIO regions for this local APIC and the I/O APIC into the page tables.
	//
	void *lapic_mmio_virt_base = phys_to_virt(lapic_init_info.mmio_phys_base);
	vmm_map_page(kstate.kernel_pml4, (uint64_t)lapic_mmio_virt_base, lapic_init_info.mmio_phys_base, PTE_RW | PTE_NX);

	void *io_apic_mmio_virt_base = phys_to_virt(io_apic_init_info.mmio_phys_base);
	vmm_map_page(kstate.kernel_pml4, (uint64_t)io_apic_mmio_virt_base, io_apic_init_info.mmio_phys_base, PTE_RW | PTE_NX);

	// Store the APIC MMIO base addresses in global kernel state so that interrupts can access them without
	// needing an extra argument.
	kstate.local_apic_mmio_base = lapic_mmio_virt_base;
	kstate.io_apic_mmio_base = io_apic_mmio_virt_base;

	// TODO: Some CPUs will automatically enable x2APIC and not allow us to disable it again, so
	// eventually we should enable x2APIC and use that if possible.

	//
	// 4. Enable the local APIC.
	//
	if (!(lapic_init_info.flags & ENABLED) && (lapic_init_info.flags & CAN_ENABLE)) {
		// According to the Intel SDM, enabling can be done either by setting bit 11 of the
		// IA32_APIC_BASE MSR, or by setting the enable/disable flag in the local APIC's spurious
		// interrupt register. Do both just to be safe.

		// Method 1: Set IA32_APIC_BASE MSR bit 11.
		uint64_t apic_base_msr_value = rdmsr(IA32_APIC_BASE_MSR);
		apic_base_msr_value |= (1 << 11);
		wrmsr(IA32_APIC_BASE_MSR, apic_base_msr_value);

		// Method 2: Set bit 8 in the spurious interrupt register. While we're at it, we'll also set the
		// spurious interrupt vector to 0xFF.
		lapic_write_register32(lapic_mmio_virt_base, LAPIC_SPURIOUS_INTERRUPT, (1 << 8) | 0xFF);

		lapic_init_info.flags |= ENABLED;
	}

	//
	// 5. Initialize the local APIC LVTs
	//
	if (lapic_init_info.flags & LINT0_ACTIVE)
		lapic_write_register32(lapic_mmio_virt_base, LAPIC_LVT_LINT0, lapic_init_info.lint0_lvt);
	else {
		uint32_t lint0_lvt = lapic_read_register32(lapic_mmio_virt_base, LAPIC_LVT_LINT0);
		lapic_write_register32(lapic_mmio_virt_base, LAPIC_LVT_LINT0, lint0_lvt | LAPIC_LVT_MASK);
	}

	if (lapic_init_info.flags & LINT1_ACTIVE)
		lapic_write_register32(lapic_mmio_virt_base, LAPIC_LVT_LINT1, lapic_init_info.lint1_lvt);
	else {
		uint32_t lint1_lvt = lapic_read_register32(lapic_mmio_virt_base, LAPIC_LVT_LINT1);
		lapic_write_register32(lapic_mmio_virt_base, LAPIC_LVT_LINT1, lint1_lvt | LAPIC_LVT_MASK);
	}

	//
	// 6. Set the spurious interrupt vector.
	//
	set_idt_gate(0xFF, (uintptr_t)spurious_handler, 0, IDT_INTERRUPT_GATE);

	//
	// 7. Initialize the I/O APIC ISA IRQ redirection entries.
	//
	uint32_t version = io_apic_read_register(io_apic_mmio_virt_base, IO_APIC_VERSION);
	uint8_t redirection_count = ((version >> 16) & 0xFF) + 1;

	for (uint8_t gsi = io_apic_init_info.gsi_base; gsi < redirection_count; gsi++) {
		uint64_t redirection_entry = (uint64_t)lapic_init_info.id << 56 | IO_APIC_REDIRECT_MASK;

		// Account for any overrides.
		bool override_found = false;
		for (size_t i = 0; i < io_apic_init_info.overrides_count; i++) {
			const struct acpi_madt_entry_io_apic_iso *iso = io_apic_init_info.overrides[i];
			if (iso->gsi == gsi) {
				if (ACPI_MADT_POLARITY(iso->flags) == ACPI_MADT_POLARITY_ACTIVE_LOW)
					redirection_entry |= IO_APIC_REDIRECT_POLARITY_ACTIVE_LOW;
				if (ACPI_MADT_TRIGGER_MODE(iso->flags) == ACPI_MADT_TRIGGER_MODE_LEVEL)
					redirection_entry |= IO_APIC_REDIRECT_TRIGGER_MODE_LEVEL;
				redirection_entry |= iso->irq_source + 0x20; // Remap outside the Intel reserved vector range.

				override_found = true;
				break;
			}
		}
		if (!override_found) {
			redirection_entry |= gsi + 0x20; // Remap outside the Intel reserved vector range.
		}

		io_apic_write_redirection_entry(io_apic_mmio_virt_base, gsi, redirection_entry);
	}

	//
	// 8. Calibrate the local APIC timer.
	//
	lapic_write_register32(lapic_mmio_virt_base, LAPIC_DIVIDE_CONFIG, 3);

	uint32_t acpi_timer_start = acpi_timer_read_counter();
	uint32_t apic_timer_start = 0xFFFFFFFF;
	lapic_write_register32(lapic_mmio_virt_base, LAPIC_INITIAL_COUNT, 0xFFFFFFFF);
	// Just waste some time.
	for (int i = 0; i < 10; i++) {
		uint32_t time = lapic_read_register32(lapic_mmio_virt_base, LAPIC_CURRENT_COUNT);
		printf("%u\n", time);
	}
	uint32_t acpi_timer_end = acpi_timer_read_counter();
	uint32_t apic_timer_end = lapic_read_register32(lapic_mmio_virt_base, LAPIC_CURRENT_COUNT);

	lapic_write_register32(lapic_mmio_virt_base, LAPIC_LVT_TIMER, LAPIC_LVT_MASK);

	if (apic_timer_end > apic_timer_start)
		PANIC("The APIC timer must have run for too long, or is not supported.");
	if (acpi_timer_start > acpi_timer_end)
		PANIC("The ACPI timer has wrapped around while calibrating the APIC timer. We don't handle this yet.");

	uint32_t apic_timer_ticks = apic_timer_start - apic_timer_end;
	uint32_t acpi_timer_ticks = acpi_timer_end - acpi_timer_start;
	uint32_t apic_frequency = apic_timer_ticks / acpi_timer_ticks * 3579545; // The ACPI timer is 3.579545 MHz according to the ACPI spec.

	// @Robustness: Mapping the timer interrupt to vector 0x20 for now. This works fine in QEMU,
	// but on other systems this may collide with another interrupt.
	set_idt_gate(0x20, (uintptr_t)apic_timer_handler, 0, IDT_INTERRUPT_GATE);

	// Set the timer to fire an interrupt every second.
	// TODO: Make the interval between interrupts smaller.
	lapic_write_register32(lapic_mmio_virt_base, LAPIC_LVT_TIMER, LAPIC_LVT_TIMER_MODE_PERIODIC | 0x20);
	lapic_write_register32(lapic_mmio_virt_base, LAPIC_DIVIDE_CONFIG, 3);
	lapic_write_register32(lapic_mmio_virt_base, LAPIC_INITIAL_COUNT, apic_frequency);
}

void apic_send_eoi(void) {
	// According to the Intel SDM, it doesn't matter what we write here. We just need to write something.
	lapic_write_register32(kstate.local_apic_mmio_base, LAPIC_EOI, 0);
}

void apic_unmask_irq(uint8_t irq) {
	uint32_t redirection_entry = io_apic_read_redirection_entry(kstate.io_apic_mmio_base, irq);
	redirection_entry &= ~IO_APIC_REDIRECT_MASK;
	io_apic_write_redirection_entry(kstate.io_apic_mmio_base, irq, redirection_entry);
}

uint32_t lapic_read_register32(void *mmio_base, uint32_t reg_offset) {
	volatile uint32_t *reg = mmio_base + reg_offset;
	return *reg;
}

void lapic_write_register32(void *mmio_base, uint32_t reg_offset, uint32_t value) {
	volatile uint32_t *reg = mmio_base + reg_offset;
	*reg = value;
}

uint32_t io_apic_read_register(void *mmio_base, uint32_t reg_index) {
	volatile uint32_t *reg_select = (volatile uint32_t *)(mmio_base + IO_APIC_REGSEL);
	volatile uint32_t *reg_win = (volatile uint32_t *)(mmio_base + IO_APIC_REGWIN);

	*reg_select = reg_index;
	return *reg_win;
}

void io_apic_write_register(void *mmio_base, uint32_t reg_index, uint32_t value) {
	volatile uint32_t *reg_select = (volatile uint32_t *)(mmio_base + IO_APIC_REGSEL);
	volatile uint32_t *reg_win = (volatile uint32_t *)(mmio_base + IO_APIC_REGWIN);

	*reg_select = reg_index;
	*reg_win = value;
}

uint64_t io_apic_read_redirection_entry(void *mmio_base, uint32_t entry_index) {
	uint32_t low_reg_index = IO_APIC_REDIRECT_TABLE_BASE + 2 * entry_index;
	uint32_t high_reg_index = low_reg_index + 1;

	uint32_t low = io_apic_read_register(mmio_base, low_reg_index);
	uint32_t high = io_apic_read_register(mmio_base, high_reg_index);

	return ((uint64_t)high << 32) | low;
}

void io_apic_write_redirection_entry(void *mmio_base, uint32_t entry_index, uint64_t value) {
	uint32_t low_reg_index = IO_APIC_REDIRECT_TABLE_BASE + 2 * entry_index;
	uint32_t high_reg_index = low_reg_index + 1;

	uint32_t low = value & 0xFFFFFFFF;
	uint32_t high = value >> 32;

	io_apic_write_register(mmio_base, low_reg_index, low);
	io_apic_write_register(mmio_base, high_reg_index, high);
}
