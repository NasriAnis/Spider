#include <int.h>

#define COM1 0x3F8

static inline void outb(uint16_t port, uint8_t v) {
	__asm__ volatile("outb %0, %1" ::"a"(v), "Nd"(port));
}
static inline uint8_t inb(uint16_t port) {
	uint8_t v;
	__asm__ volatile("inb %1, %0" : "=a"(v) : "Nd"(port));
	return v;
}

void serial_putc(char c) {
	while (!(inb(COM1 + 5) & 0x20)) {
	}
	outb(COM1, c);
}

void serial_puts(const char *s) {
	while (*s)
		serial_putc(*s++);
}

void serial_init(void) {
	outb(COM1 + 1, 0x00); // disable interrupts
	outb(COM1 + 3, 0x80); // enable DLAB
	outb(COM1 + 0, 0x03); // divisor 3 (38400 baud)
	outb(COM1 + 1, 0x00);
	outb(COM1 + 3, 0x03); // 8N1
	outb(COM1 + 2, 0xC7); // enable FIFO
	outb(COM1 + 4, 0x0B);
	serial_puts("\r\n\033[2J\033[H");
}
