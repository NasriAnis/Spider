ARCH ?= amd64

.PHONY: all deps run iso debug gdb clean test

all: deps
	make -C arch/$(ARCH)

deps:
	make -C deps/limine limine

run: deps
	make -C arch/$(ARCH) run

iso: deps
	make -C arch/$(ARCH) iso

debug: deps
	make -C arch/$(ARCH) debug

gdb: deps
	make -C arch/$(ARCH) gdb

test: deps
	make -C arch/$(ARCH) test TEST=1; rc=$$?; exit $$rc

clean:
	make -C arch/$(ARCH) clean
