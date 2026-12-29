#include <apic.h>
#include <drivers/io/keyboard.h>
#include <idt.h>
#include <io.h>
#include <pio.h>
#include <ps2_keyboard.h>

extern void keyboard_handler_stub(void);

void ps2_keyboard_init(void) {
	/* Register IRQ1 (Keyboard) at vector 0x21 */
	set_idt_gate(0x21, (uintptr_t)keyboard_handler_stub, 0, IDT_INTERRUPT_GATE);

	/* Unmask pin 1 (Keyboard) on I/O APIC */
	apic_unmask_pin(1);
}

void keyboard_handler(void) {
	unsigned char status = port_byte_in(PS2_STATUS_PORT);
	if (status & 0x01) {
		unsigned char scancode = port_byte_in(PS2_DATA_PORT);
		keyboard_on_scancode(scancode);
	}
	printf("Keyboard handler!\n");
}
