#pragma once

#include <stdint.h>

// @TODO: Document all of this. Namely:
//   - Add descriptive comments to each field.
//   - Write acronym expansions in headers.

/*
 * A common header for all ACPI tables.
 */
struct acpi_table_header {
	const char signature[4];
	const uint32_t length;
	const uint8_t revision;
	const uint8_t checksum;

	const char oem_id[6];
	const char oem_table_id[8];
	const uint32_t oem_revision;

	const uint32_t creator_id;
	const uint32_t creator_revision;
} __attribute__((packed));

//----------------------------------------------------------------------
// ACPI eXtended System Description Pointer (XSDP)
//----------------------------------------------------------------------

/*
 * The ACPI XSDP.
 */
struct acpi_xsdp {
	const char signature[8];
	const uint8_t checksum;
	const char oem_id[6];
	const uint8_t revision;
	const uint32_t __rsdt_address; // deprecated since version 2.0

	const uint32_t length;
	const uint64_t xsdt_address;
	const uint8_t extended_checksum;
	const uint8_t reserved[3];
} __attribute__((packed));

//----------------------------------------------------------------------
// ACPI Boot Graphics Record Table (BGRT)
//----------------------------------------------------------------------

/*
 * The ACPI BRGT.
 */
struct acpi_bgrt {
	const struct acpi_table_header header;

	const uint16_t version_id; // must be 1
	const uint8_t status;

	const uint8_t image_type;
	const uint64_t image_address;
	const uint32_t image_x_offset;
	const uint32_t image_y_offset;
} __attribute__((packed));

//----------------------------------------------------------------------
// ACPI Fixed ACPI Description Table (FADT)
//----------------------------------------------------------------------

/*
 * A structure used for certain entries in the ACPI FADT.
 */
struct acpi_generic_address {
	const uint8_t address_space;
	const uint8_t bit_width;
	const uint8_t bit_offset;
	const uint8_t access_size;
	const uint64_t address;
} __attribute__((packed));

/*
 * The ACPI FADT.
 */
struct acpi_fadt {
	const struct acpi_table_header header;
	const uint32_t firmware_ctrl;
	const uint32_t dsdt;

	const uint8_t reserved;

	const uint8_t preferred_power_management_profile;
	const uint16_t sci_interrupt;
	const uint32_t smi_command_port;

	const uint8_t acpi_enable;
	const uint8_t acpi_disable;

	const uint8_t s4_bios_req;
	const uint8_t pstate_control;

	const uint32_t pm1a_event_block;
	const uint32_t pm1b_event_block;
	const uint32_t pm1a_control_block;
	const uint32_t pm1b_control_block;
	const uint32_t pm2_control_block;
	const uint32_t pm_timer_block;
	const uint32_t gpe0_block;
	const uint32_t gpe1_block;

	const uint8_t pm1_event_length;
	const uint8_t pm1_control_length;
	const uint8_t pm2_control_length;
	const uint8_t pm_timer_length;
	const uint8_t gpe0_length;
	const uint8_t gpe1_length;

	const uint8_t gpe1_base;
	const uint8_t c_state_control;

	const uint16_t worst_c2_latency;
	const uint16_t worst_c3_latency;

	const uint16_t flush_size;
	const uint16_t flush_stride;

	const uint8_t duty_offset;
	const uint8_t duty_width;

	const uint8_t day_alarm;
	const uint8_t month_alarm;
	const uint8_t century;

	const uint16_t boot_architecture_flags;
	const uint8_t reserved2;
	const uint32_t flags;

	const struct acpi_generic_address reset_reg;
	const uint8_t reset_value;

	const uint8_t reserved3[3];

	const uint64_t x_firmware_control;
	const uint64_t x_dsdt;

	const struct acpi_generic_address x_pm1a_event_block;
	const struct acpi_generic_address x_pm1b_event_block;
	const struct acpi_generic_address x_pm1a_control_block;
	const struct acpi_generic_address x_pm1b_control_block;
	const struct acpi_generic_address x_pm2_control_block;
	const struct acpi_generic_address x_pm_timer_block;
	const struct acpi_generic_address x_gpe0_block;
	const struct acpi_generic_address x_gpe1_block;
} __attribute__((packed));

//----------------------------------------------------------------------
// ACPI Multiple APIC Description Table (MADT)
//----------------------------------------------------------------------

/*
 * The ACPI MADT.
 */
struct acpi_madt {
	const struct acpi_table_header header;

	const uint32_t local_apic_address;
	const uint32_t flags;

	// MADT entries are of variable size and the number of entries is unknown.
	const uint8_t entries[];
} __attribute__((packed));

/*
 * Entry types in the ACPI MADT.
 */
enum acpi_madt_entry_type : uint8_t {
	ACPI_MADT_ENTRY_LOCAL_APIC = 0,
	ACPI_MADT_ENTRY_IO_APIC = 1,
	ACPI_MADT_ENTRY_IO_APIC_ISO = 2,
	ACPI_MADT_ENTRY_IO_APIC_NMI_SOURCE = 3,
	ACPI_MADT_ENTRY_LOCAL_APIC_NMI = 4,
	ACPI_MADT_ENTRY_LOCAL_APIC_ADDRESS_OVERRIDE = 5,
	ACPI_MADT_ENTRY_LOCAL_X2APIC = 9,
} __attribute__((packed));

/*
 * Common header for all ACPI MADT entries.
 */
struct acpi_madt_entry_header {
	enum acpi_madt_entry_type type;
	const uint8_t length;
} __attribute__((packed));

/*
 * Flags for ACPI MADT entry type 0.
 */
#define ACPI_MADT_LOCAL_APIC_ENABLED 0x1
#define ACPI_MADT_LOCAL_APIC_ONLINE_CAPABLE 0x2

/*
 * ACPI MADT entry type 0.
 */
struct acpi_madt_entry_local_apic {
	const struct acpi_madt_entry_header header;

	const uint8_t acpi_processor_id;
	const uint8_t apic_id;
	const uint32_t flags;
} __attribute__((packed));

/*
 * ACPI MADT entry type 1.
 */
struct acpi_madt_entry_io_apic {
	const struct acpi_madt_entry_header header;

	const uint8_t io_apic_id;
	const uint8_t reserved;
	const uint32_t io_apic_address;
	const uint32_t gsi_base;
} __attribute__((packed));

/*
 * Flags for ACPI MADT entry types 2, 3 and 4.
 */
#define ACPI_MADT_POLARITY(flags) ((flags) & 0xff)
#define ACPI_MADT_POLARITY_DEFAULT 0b00
#define ACPI_MADT_POLARITY_ACTIVE_HIGH 0b01
#define ACPI_MADT_POLARITY_ACTIVE_LOW 0b11

#define ACPI_MADT_TRIGGER_MODE(flags) ((flags) & 0xff00)
#define ACPI_MADT_TRIGGER_MODE_DEFAULT 0b0000
#define ACPI_MADT_TRIGGER_MODE_EDGE 0b0100
#define ACPI_MADT_TRIGGER_MODE_LEVEL 0b1100

/*
 * ACPI MADT entry type 2.
 */
struct acpi_madt_entry_io_apic_iso {
	const struct acpi_madt_entry_header header;

	const uint8_t bus_source;
	const uint8_t irq_source;
	const uint32_t gsi;
	const uint16_t flags;
} __attribute__((packed));

/*
 * ACPI MADT entry type 3.
 */
struct acpi_madt_entry_io_apic_nmi_source {
	const struct acpi_madt_entry_header header;

	const uint8_t nmi_source;
	const uint8_t reserved;
	const uint16_t flags;
	const uint32_t gsi;
} __attribute__((packed));

/*
 * ACPI MADT entry type 4.
 */
struct acpi_madt_entry_local_apic_nmi {
	const struct acpi_madt_entry_header header;

	const uint8_t acpi_processor_id; // 0xFF means all processors.
	const uint16_t flags;
	const uint8_t lint; // Must be 0 or 1.
} __attribute__((packed));

/*
 * ACPI MADT entry type 5.
 */
struct acpi_madt_entry_local_apic_address_override {
	const struct acpi_madt_entry_header header;

	const uint16_t reserved;
	const uint64_t local_apic_phys;
} __attribute__((packed));

/*
 * ACPI MADT entry type 9.
 */
struct acpi_madt_entry_local_x2apic {
	const struct acpi_madt_entry_header header;

	const uint16_t reserved;
	const uint32_t local_x2apic_id;
	const uint32_t flags;
	const uint32_t acpi_id;
} __attribute__((packed));

//----------------------------------------------------------------------
// ACPI PCI Express Enhanced Configuration Mechanism (MCFG)
//----------------------------------------------------------------------

/*
 * Base address allocation entries for the ACPI MCFG.
 */
struct acpi_mcfg_base_address_allocation {
	const uint64_t base_address;
	const uint16_t pci_segment_group;
	const uint8_t pci_bus_start;
	const uint8_t pci_bus_end;
	const uint32_t reserved;
} __attribute__((packed));

/*
 * The ACPI MCFG.
 */
struct acpi_mcfg {
	const struct acpi_table_header header;

	const uint32_t reserved;
	const struct acpi_mcfg_base_address_allocation base_address_allocations[];
} __attribute__((packed));

//----------------------------------------------------------------------
// ACPI eXtended System Description Table (XSDT)
//----------------------------------------------------------------------

/*
 * The ACPI XSDT.
 */
struct acpi_xsdt {
	const struct acpi_table_header header;
	const uint64_t table_phys_addresses[];
} __attribute__((packed));

//----------------------------------------------------------------------
// ACPI System/Static Resource Affinity Table (SRAT)
//----------------------------------------------------------------------

/*
 * Entry types in the ACPI SRAT.
 */
enum acpi_srat_entry_type : uint8_t {
	ACPI_SRAT_ENTRY_PROCESSOR_LOCAL_APIC = 0,
	ACPI_SRAT_ENTRY_PROCESSOR_MEMORY = 1,
	ACPI_SRAT_ENTRY_PROCESSOR_LOCAL_X2APIC = 2,
} __attribute__((packed));

/*
 * SRAT entry flags.
 */
#define ACPI_SRAT_ENABLED 0b001
#define ACPI_SRAT_HOT_PLUGGABLE 0b010
#define ACPI_SRAT_NON_VOLATILE 0b100

/*
 * SRAT entry type 0.
 */
struct acpi_srat_entry_processor_local_apic {
	const enum acpi_srat_entry_type type; // 0 for this SRAS.
	const uint8_t length;
	const uint8_t proximity_domain_low;
	const uint8_t apic_id;
	const uint32_t flags;
	const uint8_t sapic_eid;
	const uint8_t proximity_domain_high[3];
	const uint32_t clock_domain;
} __attribute__((packed));

/*
 * SRAT entry type 1.
 */
struct acpi_srat_entry_memory {
	const enum acpi_srat_entry_type type; // 1 for this SRAS.
	const uint8_t length;
	const uint32_t domain;
	const uint8_t reserved[2];
	const uint32_t base_low;
	const uint32_t base_high;
	const uint32_t length_low;
	const uint32_t length_high;
	const uint8_t reserved2[4];
	const uint32_t flags;
	const uint8_t reserved3[8];
} __attribute__((packed));

/*
 * SRAT entry type 2.
 */
struct acpi_srat_entry_processor_local_x2apic {
	const enum acpi_srat_entry_type type; // 2 for this SRAS.
	const uint8_t length;
	const uint8_t reserved[2];
	const uint32_t proximity_domain;
	const uint32_t x2apic_id;
	const uint32_t flags;
	const uint32_t clock_domain;
	const uint8_t reserved2[4];
} __attribute__((packed));

/*
 * The ACPI SRAT.
 */
struct acpi_srat {
	const struct acpi_table_header header;

	const uint8_t reserved[12];

	// SRAT entries are of variable size and the number of entries is unknown.
	const uint8_t entries[];
} __attribute__((packed));

//----------------------------------------------------------------------
// ACPI Windows ACPI Emulated Devices Table (WAET)
//----------------------------------------------------------------------

/*
 * ACPI WAET flags.
 */
#define ACPI_WAET_RTC_GOOD 0b01
#define ACPI_WAET_ACPI_PM_TIMER_GOOD 0b10

/*
 * The ACPI WAET
 */
struct acpi_waet {
	const struct acpi_table_header header;
	const uint32_t flags;
} __attribute__((packed));

//----------------------------------------------------------------------
// ACPI Direct Memory Access Remapping (DMAR)
//----------------------------------------------------------------------

/*
 * Entry types in the ACPI DMAR.
 */
enum acpi_dmar_entry_type : uint16_t {
	ACPI_DMAR_ENTRY_HARDWARE_UNIT = 0,
	ACPI_DMAR_ENTRY_RESERVED_MEMORY = 1,
	ACPI_DMAR_ENTRY_ROOT_ATS = 2,
	ACPI_DMAR_ENTRY_HARDWARE_AFFINITY = 3,
	ACPI_DMAR_ENTRY_NAMESPACE = 4,
	ACPI_DMAR_ENTRY_SATC = 5,
	ACPI_DMAR_ENTRY_SIDP = 6,
} __attribute__((packed));

/*
 * Header common to all ACPI DMAR entries.
 */
struct acpi_dmar_entry_header {
	const enum acpi_dmar_entry_type type;
	const uint16_t length;
} __attribute__((packed));

/*
 * Device scope types.
 */
enum acpi_dmar_scope_type : uint8_t {
	ACPI_DMAR_SCOPE_NOT_USED = 0,
	ACPI_DMAR_SCOPE_ENDPOINT = 1,
	ACPI_DMAR_SCOPE_BRIDGE = 2,
	ACPI_DMAR_SCOPE_IOAPIC = 3,
	ACPI_DMAR_SCOPE_HPET = 4,
	ACPI_DMAR_SCOPE_NAMESPACE = 5,
} __attribute__((packed));

/*
 * ACPI DMAR device scope.
 */
struct acpi_dmar_device_scope {
	const enum acpi_dmar_scope_type entry_type;
	const uint8_t length;
	const uint8_t flags;
	const uint8_t reserved;
	const uint8_t enumeration_id;
	const uint8_t bus;
} __attribute__((packed));

/*
 * ACPI DMAR PCI path.
 */
struct acpi_dmar_pci_path {
	const uint8_t device;
	const uint8_t function;
} __attribute__((packed));

/*
 * Flags for ACPI DMAR entry type 0.
 */
#define ACPI_DMAR_INCLUDE_ALL 0b1

/*
 * ACPI DMAR entry type 0.
 */
struct acpi_dmar_entry_hardware_unit {
	struct acpi_dmar_entry_header header;
	const uint8_t flags;
	const uint8_t register_set_size;
	const uint16_t segment;
	const uint64_t register_base_address;
} __attribute__((packed));

/*
 * Flags for ACPI DMAR entry type 1.
 */
#define ACPI_DMAR_ALLOW_ALL 0b1

/*
 * ACPI DMAR entry type 1.
 */
struct acpi_dmar_entry_reserved_memory {
	struct acpi_dmar_entry_header header;
	const uint16_t reserved;
	const uint16_t segment;
	const uint64_t base_address; /* 4K aligned base address */
	const uint64_t end_address;	 /* 4K aligned limit address */
} __attribute__((packed));

/*
 * Flags for ACPI DMAR entry type 2.
 */
#define ACPI_DMAR_ALL_PORTS 0b1

/*
 * ACPI DMAR entry type 2.
 */
struct acpi_dmar_entry_atsr {
	const struct acpi_dmar_entry_header header;
	const uint8_t flags;
	const uint8_t reserved;
	const uint16_t segment;
} __attribute__((packed));

/*
 * ACPI DMAR entry type 3.
 */
struct acpi_dmar_entry_rhsa {
	const struct acpi_dmar_entry_header header;
	const uint32_t reserved;
	const uint64_t base_address;
	const uint32_t proximity_domain;
} __attribute__((packed));

/*
 * ACPI DMAR entry type 4.
 */
struct acpi_dmar_entry_andd {
	const struct acpi_dmar_entry_header header;
	const uint8_t reserved[3];
	const uint8_t device_number;

	// This is a union so that it has at least one char.
	union {
		char __pad;
		char device_name[0];
	};
} __attribute__((packed));

/*
 * ACPI DMAR entry type 5.
 */
struct acpi_dmar_entry_satc {
	const struct acpi_dmar_entry_header header;
	const uint8_t flags;
	const uint8_t reserved;
	const uint16_t segment;
} __attribute__((packed));

/*
 * ACPI DMAR entry type 6.
 */
struct acpi_dmar_entry_sidp {
	const struct acpi_dmar_entry_header header;
	const uint16_t reserved;
	const uint16_t segment;
} __attribute__((packed));

/*
 * Flags for ACPI DMAR.
 */
#define ACPI_DMAR_INTR_REMAP 0b001
#define ACPI_DMAR_X2APIC_OPT_OUT 0b010
#define ACPI_DMAR_X2APIC_MODE 0b100

/*
 * The ACPI DMAR.
 */
struct acpi_dmar {
	const struct acpi_table_header header;
	const uint8_t host_address_width;
	const uint8_t flags;
	const uint8_t reserved[10];

	// DMAR entries are of variable size and the number of entries is unknown.
	const uint8_t entries[];
} __attribute__((packed));

//----------------------------------------------------------------------
// OS Interface
//----------------------------------------------------------------------

/*
 * Pointers to all APIC tables. If a table is not present, the corresponding field will be 0.
 */
struct acpi_tables {
	const struct acpi_xsdp *xsdp;
	const struct acpi_bgrt *bgrt;
	const struct acpi_fadt *fadt;
	const struct acpi_madt *madt;
	const struct acpi_mcfg *mcfg;
	const struct acpi_xsdt *xsdt;
	const struct acpi_srat *srat;
	const struct acpi_waet *waet;
	const struct acpi_dmar *dmar;
} __attribute__((packed));

void acpi_parse_tables(struct acpi_tables *tables, const struct acpi_xsdp *xsdp);
