#include "test.h"
#include "qemu.h"
#include <arch.h>
#include <string.h>

extern const test_case __start_tests[], __stop_tests[];
int test_failed;

// converts an unsigned integer into base-10 ASCII text
// and print it via serial
static void put_dec(unsigned n) {
	char buf[12];
	int i = 0;
	if (n == 0) {
		serial_puts("0");
		return;
	}
	while (n) {
		buf[i++] = '0' + n % 10;
		n /= 10;
	}
	while (i--) {
		char c[2] = {buf[i], 0};
		serial_puts(c);
	}
}

static int run_one(const test_case *t) {
	test_failed = 0;
	serial_puts("  ");
	serial_puts(t->name);
	serial_puts("\n");
	t->fn();
	serial_puts(test_failed ? "  -> FAIL\n" : "  -> ok\n");
	return !test_failed;
}

// Run one test (dont forget to call test_done to check for errors)
int run_test(const char *name) {
	for (const test_case *t = __start_tests; t < __stop_tests; t++) {
		if (streq(t->name, name))
			return run_one(t);
	}
	serial_puts("[TEST] not found: ");
	serial_puts(name);
	serial_puts("\n");
	qemu_exit(TEST_FAIL);
	return 0;
}

// checks tests
void test_done(void) {
	serial_puts("[TEST] ALL PASSED\n");
	qemu_exit(TEST_PASS);
}

// Run all tests
void run_tests(void) {
	unsigned total = 0, failed = 0;
	serial_puts("[TEST] starting\n");

	for (const test_case *t = __start_tests; t < __stop_tests; t++) {
		test_failed = 0;
		serial_puts("  ");
		serial_puts(t->name);
		serial_puts("\n");
		t->fn();
		total++;
		if (test_failed)
			failed++;
	}

	if (total == 0) {
		serial_puts("[TEST] no tests found\n");
		qemu_exit(TEST_FAIL);
	}

	serial_puts("[TEST] ");
	put_dec(total - failed);
	serial_puts("/");
	put_dec(total);
	serial_puts(" passed\n");
	serial_puts(failed ? "[TEST] FAILED\n" : "[TEST] ALL PASSED\n");
	qemu_exit(failed ? TEST_FAIL : TEST_PASS);
}

void test_fail(const char *file, int line, const char *expr) {
	test_failed = 1;
	serial_puts("    FAIL: ");
	serial_puts(file);
	serial_puts(":");
	put_dec(line);
	serial_puts(": ");
	serial_puts(expr);
	serial_puts("\n");
}
