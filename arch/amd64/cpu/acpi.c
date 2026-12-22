#include <acpi.h>
#include <drivers/mem/pmm.h>
#include <string.h>

void acpi_parse_tables(struct acpi_tables *tables, const struct xsdp *xsdp) {
	tables->xsdp = xsdp;

	const struct xsdt *xsdt = phys_to_virt(xsdp->xsdt_address);
	tables->xsdt = xsdt;
	int sdt_count = (xsdt->header.length - sizeof(xsdt->header)) / 8;
	for (int i = 0; i < sdt_count; i++) {
		const struct sdt_header *header = phys_to_virt(xsdt->sdt_phys[i]);

		if (strncmp(header->signature, "BGRT", 4) == 0)
			tables->bgrt = (const struct bgrt *)header;
		if (strncmp(header->signature, "FADT", 4) == 0)
			tables->fadt = (const struct fadt *)header;
		if (strncmp(header->signature, "MADT", 4) == 0)
			tables->madt = (const struct madt *)header;
		if (strncmp(header->signature, "MCFG", 4) == 0)
			tables->mcfg = (const struct mcfg *)header;
		if (strncmp(header->signature, "SRAT", 4) == 0)
			tables->srat = (const struct srat *)header;
		if (strncmp(header->signature, "WAET", 4) == 0)
			tables->waet = (const struct waet *)header;
		if (strncmp(header->signature, "DMAR", 4) == 0)
			tables->dmar = (const struct dmar *)header;
	}
}
