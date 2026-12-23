# Spider documentation

New to the code? Read these in order:

1. [Project structure](structure.md): what each folder is for, and where new code goes.
2. [Boot process](boot.md): from the bootloader to `kmain()`.
3. [Memory](memory.md): physical memory, paging and the kernel heap.
4. [Interrupts](interrupts.md): exceptions, the keyboard, and adding a handler.

When you are working on the kernel:

- [Debugging a crash](debugging.md): reading a crash message and finding the line that caused it.
- [Writing tests](writing_tests.md): adding a test and running it in QEMU.

Some parts have their own page about how they are designed:

- [Physical memory manager](choices/pmm.md)
- [Screen output](choices/screen_output.md)
