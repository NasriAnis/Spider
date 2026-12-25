#pragma once

#include <stdint.h>

//----------------------------------------------------------------------
// APIC registers
//----------------------------------------------------------------------

/*
 * Local APIC register offsets.
 */
#define APIC_LOCAL_ID 0x20
#define APIC_LOCAL_VERSION 0x30
#define APIC_LOCAL_TASK_PRIORITY 0x80
#define APIC_LOCAL_ARBITRARION_PRIORITY 0x90
#define APIC_LOCAL_PROCESSOR_PRIORITY 0xA0
#define APIC_LOCAL_EOI 0xB0
#define APIC_LOCAL_REMOTE_READ 0xC0
#define APIC_LOCAL_LOGICAL_DESTINATION 0xD0
#define APIC_LOCAL_DESTINATION_FORMAT 0xE0
#define APIC_LOCAL_SPURIOUS_INTERRUPT 0xF0
#define APIC_LOCAL_IN_SERVICE 0x100
#define APIC_LOCAL_TRIGGER_MODE 0x180
#define APIC_LOCAL_INTERRUPT_REQUEST 0x200
#define APIC_LOCAL_ERROR_STATUS 0x280
#define APIC_LOCAL_LVT_CMCI 0x2F0
#define APIC_LOCAL_INTERRUPT_COMMAND 0x300
#define APIC_LOCAL_LVT_TIMER 0x320
#define APIC_LOCAL_LVT_THERMAL_SENSOR 0x330
#define APIC_LOCAL_LVT_PERF_COUNTERS 0x340
#define APIC_LOCAL_LVT_LINT0 0x350
#define APIC_LOCAL_LVT_LINT1 0x360
#define APIC_LOCAL_LVT_ERROR 0x370
#define APIC_LOCAL_INITIAL_COUNT 0x380
#define APIC_LOCAL_CURRENT_COUNT 0x390
#define APIC_LOCAL_DIVIDE_CONFIG 0x3E0

//----------------------------------------------------------------------
// APIC register contents
//----------------------------------------------------------------------

/*
 * APIC LVT
 */
#define APIC_LVT_DELIVERY_MODE(value) ((value) & (0b111 << 8))

#define APIC_LVT_DELIVERY_MODE_FIXED (0b000 << 8)
#define APIC_LVT_DELIVERY_MODE_SMI (0b010 << 8)
#define APIC_LVT_DELIVERY_MODE_NMI (0b100 << 8)
#define APIC_LVT_DELIVERY_MODE_NMI (0b100 << 8)
#define APIC_LVT_DELIVERY_MODE_EXTINT (0b111 << 8)
#define APIC_LVT_DELIVERY_MODE_INIT (0b101 << 8)

#define APIC_LVT_MASK (1 << 16)

void apic_init(void);
uint32_t apic_read_register32(void *mmio_base, uint32_t reg_offset);
void apic_write_register32(void *mmio_base, uint32_t reg_offset, uint32_t value);
