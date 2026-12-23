# Writing Tests

Spider runs in-kernel tests inside QEMU by compiling the kernel with `TEST=1` (`-DENABLE_TESTS`), printing results over COM1 serial, and exiting QEMU via the `isa-debug-exit` device (`0xf4`).

## How It Works

- **Test build (`make test`):** Sets `TEST=1`, defines `ENABLE_TESTS`, compiles `tests/*.c` and `tests/<arch>/*.c`, and links with `linker_test.ld` so `TEST(name)` entries are collected into the `.tests` section (`__start_tests` to `__stop_tests`).
- **Normal build (`make run`):** `ENABLE_TESTS` is undefined, test sources are excluded, and `TEST_RUN()` / `TEST_DONE()` compile to no-op `do {} while (0)` blocks.
- **Exit codes:** QEMU runs headless with `-device isa-debug-exit,iobase=0xf4,iosize=0x04`. Writing `TEST_PASS` (`0x10`) exits with code `33` (`(0x10 << 1) | 1`), `TEST_FAIL` (`0x11`) exits with code `35`, and exceeding `TEST_TIMEOUT` (default `30`s) exits with code `124`.

## Directory Layout

- `tests/test.h` — `TEST()`, `ASSERT()`, `ASSERT_EQ()`, `TEST_RUN()`, and `TEST_DONE()` macros.
- `tests/test.c` — Test runner (`run_test()`, `run_tests()`, `test_done()`) and serial output.
- `tests/qemu.h` — `qemu_exit()`, `TEST_PASS`, and `TEST_FAIL`. Each architecture implements `qemu_exit()` in `tests/<arch>/qemu.c`.
- `tests/*.c` — Architecture-independent tests (e.g., `tests/test_sanity.c`).
- `tests/<arch>/*.c` — Architecture-specific tests (e.g., `tests/amd64/test_user_paging.c`).

## Adding a Test

1. Create a `.c` file in `tests/` (for shared code) or `tests/<arch>/` (for architecture-specific code). The Makefile discovers new `.c` files automatically.
2. Include `<tests/test.h>` and define test cases with `TEST(name)`:

```c
#include <tests/test.h>

TEST(example_math) {
    int x = 2 + 2;
    ASSERT(x > 0);
    ASSERT_EQ(x, 4);
}
```

### Assertions

- `ASSERT(cond)` — Prints `file:line: cond`, marks the test failed, and returns from the test function immediately if `cond` is false.
- `ASSERT_EQ(a, b)` — Equivalent to `ASSERT((a) == (b))`.

## Triggering Tests During Boot

Tests can run at the exact boot stage they depend on using `TEST_RUN(name)`, followed by `TEST_DONE()` after the final test:

```c
#include <tests/test.h>

void kmain(void) {
    /* ... arch, pmm, paging and heap setup ... */

    TEST_RUN(kmalloc);
    TEST_DONE();
}
```

- `TEST_RUN(name)` executes the matching `TEST(name)` function and immediately exits QEMU with `TEST_FAIL` if the test fails or does not exist.
- `TEST_DONE()` prints `[TEST] ALL PASSED` and exits QEMU with `TEST_PASS` (`33`). Every `make test` path must reach `TEST_DONE()`, otherwise QEMU stays alive until `TEST_TIMEOUT` fails the run.
- To run all registered `TEST(...)` cases at once instead of individual hooks, call `run_tests()`.

> **Note:** Leave TEST_RUN() and TEST_DONE() permanently in the kernel code—do not remove them after testing. When building normally with make run, ENABLE_TESTS is undefined and both macros compile to nothing (do {} while (0)), adding zero overhead to the kernel.

## Running Tests

```bash
make test                  # Build with TEST=1 and run in QEMU
TEST_TIMEOUT=10 make test  # Override the default 30-second timeout
```

If a test hangs or triggers a CPU exception, check `arch/<arch>/qemu.log` for the faulting vector and `CR2` address.
