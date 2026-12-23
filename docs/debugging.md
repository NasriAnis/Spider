# Debugging a Crash

When the CPU raises an exception, the kernel prints where it happened and stops:

```
[x] Interrupt occurred: Page Fault
    RIP: 0xFFFFFFFF80003C70
    Error code: 0x2
    CR2 (faulting address): 0xDEADBEEF000
```

- **RIP:** the instruction that crashed.
- **Error code:** extra details from the CPU, `0x0` for exceptions that don't have one.
- **CR2:** the address the code tried to access (page faults only).

## Find the line that crashed

Give the RIP value to `addr2line`:

```bash
addr2line -fe build/Spider-x86_64 0xFFFFFFFF80003C70
```

It prints the function, then the file and line.

> **Note:** Use the same build that crashed. `make run` runs `make clean` when QEMU closes, so run `addr2line` while QEMU is still open, or rebuild the same code with `make` first.

## Page fault error codes

The error code is a sum of these values:

| Value | Meaning |
|---|---|
| `0x1` | The page is mapped, but the access is not allowed (if not set: the page is not mapped) |
| `0x2` | Write (if not set: read) |
| `0x4` | Came from user mode (if not set: kernel) |
| `0x10` | Instruction fetch |

For example, `0x2` is a kernel write to an unmapped page.
