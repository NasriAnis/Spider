#pragma once

#include <int.h>

static inline void cpuid(uint32_t leaf, uint32_t subleaf,
	uint32_t *eax, uint32_t *ebx,
	uint32_t *ecx, uint32_t *edx) {
	__asm__ volatile("cpuid"
					 : "=a"(*eax), "=b"(*ebx), "=c"(*ecx), "=d"(*edx)
					 : "a"(leaf), "c"(subleaf));
}

/*
 * x86_64 specific MSRs
 */
#define IA32_APIC_BASE_MSR 0x01B

static inline uint64_t rdmsr(uint32_t msr) {
	uint32_t value_high, value_low;
	asm volatile("rdmsr"
				 : "=d"(value_high), "=a"(value_low)
				 : "c"(msr));
	return ((uint64_t)value_high << 32) | value_low;
}

static inline void wrmsr(uint32_t msr, uint64_t value) {
	uint32_t value_high = value >> 32;
	uint32_t value_low = value & 0xFFFFFFFF;
	asm volatile("wrmsr"
				 :
				 : "d"(value_high), "a"(value_low), "c"(msr));
}
