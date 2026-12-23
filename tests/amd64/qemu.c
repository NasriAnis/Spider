#include "../qemu.h"
#include <arch/amd64/include/pio.h>

void qemu_exit(uint8_t code) {
	port_byte_out(0xf4, code);
	for (;;)
		__asm__ volatile("hlt");
}
