#pragma once

#include <stdint.h>

// APIC register offsets.
#define APIC_LOCAL_SPURIOUS_INTERRUPT_REG_OFFSET 0xF0
#define APIC_LOCAL_ID_REG_OFFSET 0x30

void apic_init(void);
uint32_t apic_read_register(uint32_t *register_address);
void apic_write_register(uint32_t *register_address, uint32_t value);
