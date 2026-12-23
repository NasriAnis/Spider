ARCH ?= amd64

# Short output by default, `make V=1` shows the full commands
ifneq ($(V),1)
Q := @
MAKEFLAGS += --no-print-directory
endif

.PHONY: all deps run run-serial iso debug gdb clean test check-arch

all: deps
	$(Q)$(MAKE) -C arch/$(ARCH)

deps:
	$(Q)$(MAKE) $(if $(Q),-s) -C deps/limine limine

run: deps
	$(Q)$(MAKE) -C arch/$(ARCH) run

run-serial: deps
	$(Q)$(MAKE) -C arch/$(ARCH) run-serial

iso: deps
	$(Q)$(MAKE) -C arch/$(ARCH) iso

debug: deps
	$(Q)$(MAKE) -C arch/$(ARCH) debug

gdb: deps
	$(Q)$(MAKE) -C arch/$(ARCH) gdb

test: deps
	$(Q)$(MAKE) -C arch/$(ARCH) test TEST=1; rc=$$?; exit $$rc

# vga.c drives PC hardware, so it is allowed to use amd64 headers
GENERIC_FILES := $(filter-out drivers/video/vga.c, \
	$(shell find kernel drivers lib -name '*.[ch]') $(wildcard tests/*.[ch]))
CHECK_FLAGS := -ffreestanding -fsyntax-only -w -DENABLE_TESTS \
	-I. -Ilib -Idrivers -Iarch/include -Ideps

# Fail if generic code depends on a specific architecture
check-arch:
	@echo "Looking for inline assembly and arch/$(ARCH)/ includes"
	@! grep -nE '\basm\b|__asm__|[<"]arch/$(ARCH)/' $(GENERIC_FILES)
	@echo "Compiling without the $(ARCH) headers"
	@for file in $(filter %.c,$(GENERIC_FILES)); do \
		$(CC) $(CHECK_FLAGS) $$file || exit 1; \
	done
	@echo "== PASS =="

clean:
	$(Q)$(MAKE) -C arch/$(ARCH) clean
