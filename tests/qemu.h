#pragma once

#include <int.h>

#define TEST_PASS 0x10 // QEMU exit code 33
#define TEST_FAIL 0x11 // QEMU exit code 35

// Implemented in tests/<arch>/qemu.c
void qemu_exit(uint8_t code);
