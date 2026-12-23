#ifndef MEMMAP_H
#define MEMMAP_H

#include <int.h>

/*
 * Memory map regions strcutre gathered from LMINE
 */

#define MEMMAP_USABLE 0
#define MEMMAP_RESERVED 1
#define MEMMAP_ACPI_RECLAIMABLE 2
#define MEMMAP_ACPI_NVS 3
#define MEMMAP_BAD_MEMORY 4
#define MEMMAP_BOOTLOADER_RECLAIMABLE 5
#define MEMMAP_EXECUTABLE_AND_MODULES 6
#define MEMMAP_FRAMEBUFFER 7
#define MEMMAP_RESERVED_MAPPED 8

#define MEMMAP_MAX 256

struct entries {
	uintptr_t base;
	uint64_t length;
	uint64_t type;
};

struct mem_map {
	uint32_t regions_number;
	uint64_t highest_address;
	struct entries region[MEMMAP_MAX];
};

#endif /* MEMMAP_H */
