#pragma once

#include <stdbool.h>
#include <stdint.h>

bool acpi_timer_init(void);
uint32_t acpi_timer_read_counter(void);
