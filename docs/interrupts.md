# Interrupts

An interrupt makes the CPU stop what it is doing and run a handler. It can come from the CPU itself, when an instruction fails, or from a device, like the keyboard when a key is pressed.

Each interrupt has a number, called its *vector*. The CPU uses it to find the handler in a table, the IDT (`arch/amd64/cpu/idt.c`):

| Vector | Used for |
|---|---|
| `0x00` to `0x1F` | CPU exceptions |
| `0x20` to `0x2F` | Devices, through the PIC |
| The rest | Nothing for now |

Any vector without a handler of its own goes to `default_isr_stub`, which stops the CPU without printing anything. If the kernel freezes silently, this is one place to check.

## Exceptions

Exceptions go through a small assembly stub in `cpu/interrupts/cpu.s`, which saves the registers and calls `cpu_interrupts_handler()` in `cpu/isr.c`. The kernel can't recover from an exception yet, so the handler prints what happened and stops. [Debugging a crash](debugging.md) explains how to read that message.

Double faults are a special case. They often happen because the stack itself is broken, and the CPU needs a working stack to call the handler. So this one runs on its own 16 KiB stack, set up in `cpu/tss.c`.

## Device interrupts

Device interrupts are routed through chips called APICs (`cpu/apic.c`) in the following way:

1. The device's interrupt line is connected physically to an I/O APIC input pin, also referred to as an IRQ.
2. The I/O APIC forwards device interrupts to local APICs integrated into each logical processor. How this forwarding is done is configurable through registers on the I/O APIC.

The number of IRQs on each I/O APIC, as well as which devices are connected to which IRQ, can be found by parsing the ACPI tables. This is not done by Spider yet. IRQs can be mapped to any interrupt vector, but Spider holds to some conventions for simplicity:

- Devices that were historically connected to the PIC IRQs 0 - 15 are mapped sequentially to interrupt vectors `0x20` - `0x2E`. Note that the PIC IRQs are not necessarily one-to-one with the APIC IRQs, so Spider does some remapping to make this happen.
- The spurious interrupt is mapped to interrupt vector `0xFF`, far away from any other active interrupt vectors.

All the IRQs are masked at boot. A driver unblocks its own when it is ready.

### Example: the keyboard

1. A key is pressed, and the keyboard raises IRQ 1 on the I/O APIC, which is vector `0x21`.
2. `keyboard_handler_stub` saves the registers and calls `keyboard_handler()`.
3. The handler reads the scancode and gives it to `keyboard_on_scancode()`, which turns it into a character and stores it in a buffer.
4. The stub tells the PIC that we are done, restores the registers and returns.

`getchar()` and `readline()` read from this buffer. Nothing calls them at the moment.

## Adding a handler

1. **Write the C function.** Keep it short: read what the device has to say, store it, and return.
2. **Write the assembly stub.** Copy `cpu/interrupts/keyboard.s`, then change the names and the IRQ number passed to `pic_send_eoi`. Without that call, the PIC never sends this interrupt again.
3. **Register and unblock it:**

```c
set_idt_gate(0x20 + irq, (uintptr_t)my_handler_stub, 0, IDT_INTERRUPT_GATE);
pic_unmask_irq(irq);
```

Do this after `init_idt()`, because it resets the whole table.
