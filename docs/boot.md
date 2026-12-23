# Boot process

This page follows Spider from the moment the bootloader starts it until the welcome message appears.

## What Spider needs

- **UEFI firmware.** Legacy BIOS is not supported. The kernel detects it and stops with an error message.
- **A 32-bit RGB framebuffer**, if you want something on the screen. Without one, all messages go to the serial port.

## 1. Limine loads the kernel

[Limine](https://github.com/limine-bootloader/limine) is the bootloader. It reads `limine.conf`, loads `spider.elf` into memory, switches the CPU to 64-bit mode with paging enabled, and jumps to `_start`.

The kernel gets information from Limine through *requests*. A request is a small structure placed in a special section of the kernel file. Limine looks for them before starting the kernel and fills in a pointer to each answer. They are all at the top of `arch/amd64/boot/limine.c`:

| Request | What we get |
|---|---|
| Framebuffer | Address and size of the screen |
| Firmware type | BIOS or UEFI |
| Memory map | Which parts of memory are usable |
| HHDM | The offset used to reach physical memory |
| Executable address | Where the kernel was loaded |
| RSDP | The entry point to the ACPI tables |

## 2. `_start`

`arch/amd64/boot/boot.s` is the first code of ours that runs. It disables interrupts, sets up a 16 KiB stack and calls `kmain()`. If `kmain()` ever returns, it halts the CPU in a loop.

## 3. `kmain()`

`kmain()`, in `kernel/kernel.c`, starts everything else. The order matters, because each step relies on the ones before it.

It first calls `init_arch()`, in `arch/amd64/init.c`, to set up the processor:

| Step | Why it is there |
|---|---|
| Serial port | Comes first, so there is always somewhere to print an error |
| Limine answers | Sets up the screen, checks for UEFI, then fills in `kstate` |
| GDT and TSS | Our own segments, and a separate stack for double faults |
| Interrupts and keyboard | From here on, an exception prints a message instead of silently rebooting |

The rest is the same on every architecture, except for paging, which goes through `arch_init_paging()`:

| Step | Why it is there |
|---|---|
| Physical memory manager | Needs the memory map from Limine |
| Paging | Needs physical memory to build its tables |
| Reclaim Limine's memory | Done by `arch_init_paging()`. Only safe now: until we switched to our own page tables, the CPU was still using Limine's |
| Kernel heap | Needs both physical memory and paging |

Every main step prints an `[ok]` line. If the boot stops, the last `[ok]` tells you which step to look at: the problem is in the one that comes after it.

In a test build, each test runs right after the part it needs, and QEMU exits after the last one. See [Writing tests](writing_tests.md).

## 4. The end

`kmain()` prints the spider and the welcome message, then returns to `_start`, which halts the CPU. Interrupts are still enabled, but there is nothing else to run yet: Spider has no processes or user space for now.
