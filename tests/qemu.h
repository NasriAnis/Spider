#pragma once

#include <arch/amd64/include/pio.h>
#include <int.h>

#define TEST_PASS 0x10 // QEMU exit code 33
#define TEST_FAIL 0x11 // QEMU exit code 35

static inline void qemu_exit(uint8_t code) {
	port_byte_out(0xf4, code);
	for (;;)
		__asm__ volatile("hlt");
}
