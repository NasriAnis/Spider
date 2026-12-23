#include <acpi.h>
#include <apic.h>
#include <io.h>
#include <kernel/kernel.h>
#include <kernel/logs.h>

void apic_init(void) {
	const struct acpi_madt *madt = kstate.acpi_tables.madt;
	if (madt == 0)
		PANIC("MADT is not available!");

	printf("local_apic_address: %x\n", madt->local_apic_address);

	struct acpi_madt_entry_iterator iterator = acpi_make_madt_entry_iterator(madt);
	int i = 0;
	while (acpi_madt_entry_iterator_next(&iterator)) {
		printf("Entry %d\n", i++);
		printf("    type: %d\n", iterator.entry->type);

		switch (iterator.entry->type) {
		case ACPI_MADT_ENTRY_LOCAL_APIC: {
			const struct acpi_madt_entry_local_apic *local_apic = (const struct acpi_madt_entry_local_apic *)iterator.entry;

			printf("    acpi_processor_id: %c\n", local_apic->acpi_processor_id + '0');
			printf("    apic_id: %c\n", local_apic->apic_id + '0');
			// @TODO: Check ACPI_MADT_LOCAL_APIC_ENABLED and ACPI_MADT_LOCAL_APIC_ONLINE_CAPABLE.
			// Enable if not enabled and online capable.
			printf("    flags: %x\n", local_apic->flags);
		} break;

		case ACPI_MADT_ENTRY_IO_APIC: {
			const struct acpi_madt_entry_io_apic *io_apic = (const struct acpi_madt_entry_io_apic *)iterator.entry;

			printf("    io_apic_id: %c\n", io_apic->io_apic_id + '0');
			printf("    io_apic_address: %x\n", io_apic->io_apic_address);
			printf("    gsi_base: %x\n", io_apic->gsi_base);
		} break;

		case ACPI_MADT_ENTRY_IO_APIC_ISO: {
			const struct acpi_madt_entry_io_apic_iso *io_apic_iso = (const struct acpi_madt_entry_io_apic_iso *)iterator.entry;

			// @TODO: Somehow account for IRQ <-> GSI relationships here.
			printf("    bus_source: %c\n", io_apic_iso->bus_source + '0');
			printf("    irq_source: %c\n", io_apic_iso->irq_source + '0');
			printf("    gsi: %x\n", io_apic_iso->gsi);
			printf("    flags: %d\n", io_apic_iso->flags);
		} break;

			// @TODO
		case ACPI_MADT_ENTRY_IO_APIC_NMI_SOURCE:
			// @TODO: Somehow account for I/O APIC NMI <-> GSI relationships here.
			break;

		case ACPI_MADT_ENTRY_LOCAL_APIC_NMI: {
			// @TODO: Set local APIC LINT# LVT entries.
			const struct acpi_madt_entry_local_apic_nmi *local_apic_nmi = (const struct acpi_madt_entry_local_apic_nmi *)iterator.entry;

			printf("    acpi_processor_id: %c\n", local_apic_nmi->acpi_processor_id + '0');
			printf("    flags: %d\n", local_apic_nmi->flags);
			printf("    lint: %c\n", local_apic_nmi->lint + '0');
		} break;

			// @TODO
		case ACPI_MADT_ENTRY_LOCAL_APIC_ADDRESS_OVERRIDE:
			// @TODO: If present, override the address of the local APIC.
			break;
		case ACPI_MADT_ENTRY_LOCAL_X2APIC:
			break;
		}
	}
}
