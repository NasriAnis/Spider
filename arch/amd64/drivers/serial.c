#include <pio.h>

#define COM1 0x3F8

void serial_putc(char c) {
	while (!(port_byte_in(COM1 + 5) & 0x20)) {
	}
	port_byte_out(COM1, c);
}

void serial_puts(const char *s) {
	while (*s)
		serial_putc(*s++);
}

void serial_init(void) {
	port_byte_out(COM1 + 1, 0x00); // disable interrupts
	port_byte_out(COM1 + 3, 0x80); // enable DLAB
	port_byte_out(COM1 + 0, 0x03); // divisor 3 (38400 baud)
	port_byte_out(COM1 + 1, 0x00);
	port_byte_out(COM1 + 3, 0x03); // 8N1
	port_byte_out(COM1 + 2, 0xC7); // enable FIFO
	port_byte_out(COM1 + 4, 0x0B);
	serial_puts("\r\n\033[2J\033[H");
}
