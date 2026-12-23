# Project structure

Spider is split in two: code that depends on the processor, and code that doesn't. Everything specific to amd64 lives in `arch/amd64/`. The rest should, as much as possible, work on any architecture.

| Folder | What it contains |
|---|---|
| `arch/amd64/boot/` | The entry point (`boot.s`) and the code that reads Limine's answers |
| `arch/amd64/cpu/` | GDT, TSS, interrupts and paging |
| `arch/amd64/drivers/` | Drivers for PC hardware: serial port and PS/2 keyboard |
| `arch/amd64/include/` | Headers for amd64 code |
| `arch/include/` | What the generic code can expect from every architecture |
| `kernel/` | `kmain()`, the console, the heap and the shared kernel state |
| `drivers/` | Display, font, keyboard input, ACPI tables and the physical memory manager |
| `lib/` | Small helpers: strings, memory functions and `printf` |
| `tests/` | Tests that run inside the kernel |
| `assets/` | The console font |
| `deps/` | Limine and the UEFI firmware used by QEMU |

The two sides talk through `arch/include/arch.h`, which lists what every architecture has to provide: turning interrupts on and off, mapping memory, writing to the serial port. Generic code should only use that, and never include a header from `arch/amd64/`. If something is missing, add a function to `arch.h` and implement it in `arch/amd64/`.

The other direction is fine: architecture code can call the rest of the kernel. The PS/2 driver, for example, passes what it reads to the generic keyboard code.

### Checking the separation

```bash
make check-arch
```

This command fails if generic code depends on a specific architecture. It looks for inline assembly and for includes from `arch/amd64/`, then compiles every generic file without the amd64 headers. Run it after changing anything in `kernel/`, `drivers/`, `lib/` or `tests/`.

If it fails, the message shows the file and line. The fix is usually to move the code to `arch/amd64/` and call it through a function in `arch.h`.

`drivers/video/vga.c` is skipped, because it drives hardware that only exists on PCs.

## Shared state: `kstate`

Some information is needed all over the kernel, like the memory map or the current display driver. It is kept in one global structure, `kstate`, defined in `kernel/kstate.h`:

| Field | What it holds |
|---|---|
| `hhdm_offset` | The offset between a physical address and its virtual address (see [Memory](memory.md)) |
| `kernel_physical_base`, `kernel_physical_end` | Where the kernel is in RAM |
| `kernel_virtual_base`, `kernel_virtual_end` | Where the kernel is in virtual memory |
| `acpi_tables` | Pointers to the ACPI tables that were found |
| `memmap` | The list of memory regions reported by the bootloader |
| `display` | The current display driver, or `NULL` if there is no screen |

The rule for adding to it is simple: **if several files need a variable, it goes in `kstate`. If only one file needs it, it is `static` in that file.** The heap's block list, for example, is private to `kernel/alloc.c`, because nothing else should touch it.

## Where to put new code

- **It uses amd64 registers, instructions or I/O ports:** `arch/amd64/`.
- **It drives a device, but not in a PC-specific way:** `drivers/`.
- **It is core kernel logic:** `kernel/`.
- **It is a small helper with no state:** `lib/`.

The Makefile finds new `.c` and `.s` files in these folders by itself, so there is no list to update.

A constant used by several files belongs in a header: `arch/amd64/include/` if it is about amd64, `arch/include/` if generic code needs it too. `PAGE_SIZE`, in `arch/include/page.h`, is an example of the second case.
