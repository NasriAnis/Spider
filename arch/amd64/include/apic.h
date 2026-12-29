#pragma once

#include <stdint.h>

//----------------------------------------------------------------------
// Local APIC register offsets
//----------------------------------------------------------------------

#define LAPIC_ID 0x20
#define LAPIC_VERSION 0x30
#define LAPIC_TASK_PRIORITY 0x80
#define LAPIC_ARBITRARION_PRIORITY 0x90
#define LAPIC_PROCESSOR_PRIORITY 0xA0
#define LAPIC_EOI 0xB0
#define LAPIC_REMOTE_READ 0xC0
#define LAPIC_LOGICAL_DESTINATION 0xD0
#define LAPIC_DESTINATION_FORMAT 0xE0
#define LAPIC_SPURIOUS_INTERRUPT 0xF0
#define LAPIC_IN_SERVICE 0x100
#define LAPIC_TRIGGER_MODE 0x180
#define LAPIC_INTERRUPT_REQUEST 0x200
#define LAPIC_ERROR_STATUS 0x280
#define LAPIC_LVT_CMCI 0x2F0
#define LAPIC_INTERRUPT_COMMAND 0x300
#define LAPIC_LVT_TIMER 0x320
#define LAPIC_LVT_THERMAL_SENSOR 0x330
#define LAPIC_LVT_PERF_COUNTERS 0x340
#define LAPIC_LVT_LINT0 0x350
#define LAPIC_LVT_LINT1 0x360
#define LAPIC_LVT_ERROR 0x370
#define LAPIC_INITIAL_COUNT 0x380
#define LAPIC_CURRENT_COUNT 0x390
#define LAPIC_DIVIDE_CONFIG 0x3E0

//----------------------------------------------------------------------
// Local APIC register contents
//----------------------------------------------------------------------

/*
 * APIC LVT
 */
#define LAPIC_LVT_DELIVERY_MODE(value) ((value) & (0b111 << 8))

#define LAPIC_LVT_DELIVERY_MODE_FIXED (0b000 << 8)
#define LAPIC_LVT_DELIVERY_MODE_SMI (0b010 << 8)
#define LAPIC_LVT_DELIVERY_MODE_NMI (0b100 << 8)
#define LAPIC_LVT_DELIVERY_MODE_NMI (0b100 << 8)
#define LAPIC_LVT_DELIVERY_MODE_EXTINT (0b111 << 8)
#define LAPIC_LVT_DELIVERY_MODE_INIT (0b101 << 8)

#define LAPIC_LVT_MASK (1 << 16)

/*
 * APIC Timer LVT
 */
#define LAPIC_LVT_TIMER_MODE(value) ((value) & (0b11 << 17))
#define LAPIC_LVT_TIMER_MODE_ONESHOT (0b00 << 17)
#define LAPIC_LVT_TIMER_MODE_PERIODIC (0b01 << 17)
#define LAPIC_LVT_TIMER_MODE_TSC_DEADLINE (0b10 << 17)

//----------------------------------------------------------------------
// I/O APIC registers
//----------------------------------------------------------------------

#define IO_APIC_REGSEL 0x00
#define IO_APIC_REGWIN 0x10

#define IO_APIC_ID 0x0
#define IO_APIC_VERSION 0x1
#define IO_APIC_ARB 0x2
#define IO_APIC_REDIRECT_TABLE_BASE 0x10

//----------------------------------------------------------------------
// I/O APIC register contents
//----------------------------------------------------------------------

#define IO_APIC_REDIRECT_POLARITY_ACTIVE_LOW (1 << 13)
#define IO_APIC_REDIRECT_TRIGGER_MODE_LEVEL (1 << 15)
#define IO_APIC_REDIRECT_MASK (1 << 16)

//----------------------------------------------------------------------
// External API
//----------------------------------------------------------------------

void apic_init(void);
void apic_send_eoi(void);
void apic_unmask_irq(uint8_t irq);

uint32_t lapic_read_register32(void *mmio_base, uint32_t reg_offset);
void lapic_write_register32(void *mmio_base, uint32_t reg_offset, uint32_t value);

uint32_t io_apic_read_register(void *mmio_base, uint32_t reg_index);
void io_apic_write_register(void *mmio_base, uint32_t reg_index, uint32_t value);

uint64_t io_apic_read_redirection_entry(void *mmio_base, uint32_t entry_index);
void io_apic_write_redirection_entry(void *mmio_base, uint32_t entry_index, uint64_t value);
