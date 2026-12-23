#include "acpi.h"
#include <drivers/mem/pmm.h>
#include <stdbool.h>
#include <string.h>

/*
 * Validates an ACPI table's checksum. Adding all the bytes of the table should result in 0.
 */
static bool validate_checksum(const struct acpi_table_header *header) {
	uint8_t sum = 0;

	for (size_t i = 0; i < header->length; i++) {
		sum += ((uint8_t *)header)[i];
	}

	return sum == 0;
}

/*
 * Parse the ACPI tables, validate them and store their addresses in `tables`.
 */
void acpi_parse_tables(struct acpi_tables *tables, const struct acpi_xsdp *xsdp) {
	// Trust that limine already did checksum validation on the XSDP.
	tables->xsdp = xsdp;

	const struct acpi_xsdt *xsdt = phys_to_virt(xsdp->xsdt_address);
	if (!validate_checksum(&xsdt->header))
		// The XSDT is invalid, so we can't trust any table addresses it contains.
		return;

	tables->xsdt = xsdt;
	size_t entry_count = (xsdt->header.length - sizeof(xsdt->header)) / 8;
	for (size_t i = 0; i < entry_count; i++) {
		const struct acpi_table_header *header = phys_to_virt(xsdt->table_phys_addresses[i]);
		if (!validate_checksum(header))
			continue;

		if (strncmp(header->signature, "BGRT", 4) == 0)
			tables->bgrt = (const struct acpi_bgrt *)header;
		if (strncmp(header->signature, "FACP", 4) == 0)
			tables->fadt = (const struct acpi_fadt *)header;
		if (strncmp(header->signature, "APIC", 4) == 0)
			tables->madt = (const struct acpi_madt *)header;
		if (strncmp(header->signature, "MCFG", 4) == 0)
			tables->mcfg = (const struct acpi_mcfg *)header;
		if (strncmp(header->signature, "SRAT", 4) == 0)
			tables->srat = (const struct acpi_srat *)header;
		if (strncmp(header->signature, "WAET", 4) == 0)
			tables->waet = (const struct acpi_waet *)header;
		if (strncmp(header->signature, "DMAR", 4) == 0)
			tables->dmar = (const struct acpi_dmar *)header;
	}
}

/*
 * Construct an iterator over ACPI MADT entries.
 */
struct acpi_madt_entry_iterator acpi_make_madt_entry_iterator(const struct acpi_madt *madt) {
	return (struct acpi_madt_entry_iterator){
		.base = (const struct acpi_madt_entry_header *)madt->entries,
		.max_bytes = madt->header.length - sizeof(*madt),
		.entry = 0,
	};
}

/*
 * Get the next MADT entry in the provided iterator. Returns `false` if there are no more entries.
 *
 * After calling, the current entry is stored in `iterator->entry`.
 */
bool acpi_madt_entry_iterator_next(struct acpi_madt_entry_iterator *iterator) {
	// First iteration.
	if (iterator->entry == 0) {
		iterator->entry = iterator->base;
		return iterator->max_bytes != 0;
	}

	uint8_t *base_byte_pointer = (uint8_t *)iterator->base;
	uint8_t *next_entry_byte_pointer = (uint8_t *)iterator->entry + iterator->entry->length;
	iterator->entry = (const struct acpi_madt_entry_header *)next_entry_byte_pointer;
	return (size_t)next_entry_byte_pointer - (size_t)base_byte_pointer < iterator->max_bytes;
}
