#pragma once

#include "qemu.h"

typedef struct {
	const char *name;
	void (*fn)(void);
} test_case;

#define TEST(name)                                                       \
	static void test_##name(void);                                       \
	static const test_case _tc_##name                                    \
		__attribute__((used, section(".tests"))) = {#name, test_##name}; \
	static void test_##name(void)

extern int test_failed;
void test_fail(const char *file, int line, const char *expr);

#define ASSERT(cond)                              \
	do {                                          \
		if (!(cond)) {                            \
			test_fail(__FILE__, __LINE__, #cond); \
			return;                               \
		}                                         \
	} while (0)

#define ASSERT_EQ(a, b) ASSERT((a) == (b))

void run_tests(void); // run all tests

int run_test(const char *name); // returns 1 on pass, 0 on fail
void test_done(void);			// exits QEMU with pass

#ifdef ENABLE_TESTS
#define TEST_RUN(name)            \
	do {                          \
		if (!run_test(#name))     \
			qemu_exit(TEST_FAIL); \
	} while (0)
#define TEST_DONE() test_done()
#else
#define TEST_RUN(name) \
	do {               \
	} while (0)
#define TEST_DONE() \
	do {            \
	} while (0)
#endif
