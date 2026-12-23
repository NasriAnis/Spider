ARCH ?= amd64

# Short output by default, `make V=1` shows the full commands
ifneq ($(V),1)
Q := @
MAKEFLAGS += --no-print-directory
endif

.PHONY: all deps run run-serial iso debug gdb clean test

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

clean:
	$(Q)$(MAKE) -C arch/$(ARCH) clean
