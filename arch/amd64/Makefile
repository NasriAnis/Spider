ROOT := $(abspath ../..)
SRC_DIRS := $(ROOT)/kernel $(ROOT)/drivers $(ROOT)/lib $(ROOT)/font $(ROOT)/shell

CC        = gcc
CFLAGS    = -m64 -march=x86-64 -ffreestanding -Wall -Wextra -g \
			-fno-pie -fno-pic -fno-stack-protector \
			-I$(ROOT) -I$(ROOT)/lib -I$(ROOT)/drivers -I$(ROOT)/arch/include \
		 	-I$(ROOT)/arch/amd64/include -I$(ROOT)/shell -I$(ROOT)/deps \
			-MMD -MP -mcmodel=kernel -mno-red-zone -mgeneral-regs-only
AS        = as -g --64

LINKER := linker.ld

C_SOURCES := $(sort \
    $(shell find $(SRC_DIRS) -name '*.c') \
    $(shell find ../include -name '*.c') \
    $(shell find . -name '*.c'))
S_SOURCES := $(sort \
    $(shell find $(SRC_DIRS) -name '*.s') \
    $(shell find . -name '*.s'))

TEST_TIMEOUT ?= 30
TEST ?= 0
TEST_STAMP := $(ROOT)/build/.test_$(TEST)

ifeq ($(TEST),1)
CFLAGS    += -DENABLE_TESTS
C_SOURCES += $(sort $(wildcard $(ROOT)/tests/*.c) \
                    $(wildcard $(ROOT)/tests/amd64/*.c))
LINKER := linker_test.ld
endif

OBJS      = $(C_SOURCES:.c=.o) $(S_SOURCES:.s=.o)
DEPS      = $(OBJS:.o=.d)

FONT_OBJECT = $(ROOT)/assets/font/font_object.o

TARGET    = $(ROOT)/build/Spider-x86_64
ISO       = $(ROOT)/build/spider.iso
ISODIR    = $(ROOT)/build/isodir

QEMU      = qemu-system-x86_64
QEMU_BASE_FLAGS = -no-reboot -D qemu.log \
		-d int,cpu_reset \
		-cpu qemu64 \
		-m 16G \
		-bios $(ROOT)/deps/ovmf/RELEASEX64_OVMF.fd \
		-cdrom $(ISO)

LIMINE = $(ROOT)/deps/limine
LIMINE_BIN = $(LIMINE)/limine

-include $(DEPS)

.PHONY: all run test gdb debug iso clean

all: $(TARGET)

run: iso
	$(QEMU) $(QEMU_BASE_FLAGS) -s
	$(MAKE) clean

QEMU_TEST_FLAGS = -display none -serial stdio -monitor none \
                  -device isa-debug-exit,iobase=0xf4,iosize=0x04

test: iso
	@timeout $(TEST_TIMEOUT) $(QEMU) $(QEMU_BASE_FLAGS) $(QEMU_TEST_FLAGS) \
		</dev/null; rc=$$?; \
	if   [ $$rc -eq 33  ]; then echo "== PASS =="; exit 0; \
	elif [ $$rc -eq 124 ]; then echo "== TIMEOUT or crash (see qemu.log) =="; exit 1; \
	else echo "== FAIL (exit $$rc) =="; exit 1; fi

gdb:
	gdb -ex "set disassembly-flavor intel" \
		-ex "target remote localhost:1234" \
		-ex "set architecture i386:x86-64" \
		-ex "symbol-file $(TARGET)"

debug: iso
	setsid $(QEMU) -s -S $(QEMU_BASE_FLAGS) &
	gdb -ex "set disassembly-flavor intel" \
		-ex "target remote localhost:1234" \
		-ex "set architecture i386:x86-64" \
		-ex "symbol-file $(TARGET)" \
		-ex "break kmain"
	$(MAKE) clean

iso: $(TARGET) $(LIMINE_BIN)
	rm -rf $(ISODIR)
	mkdir -p $(ISODIR)/boot/limine $(ISODIR)/EFI/BOOT
	cp $(TARGET) $(ISODIR)/boot/spider.elf
	cp limine.conf $(ISODIR)/boot/limine/
	cp $(LIMINE)/limine-bios.sys $(LIMINE)/limine-bios-cd.bin $(LIMINE)/limine-uefi-cd.bin $(ISODIR)/boot/limine/
	cp $(LIMINE)/BOOTX64.EFI $(ISODIR)/EFI/BOOT/
	xorriso -as mkisofs -R -r -J -b boot/limine/limine-bios-cd.bin \
		-no-emul-boot -boot-load-size 4 -boot-info-table -hfsplus \
		-apm-block-size 2048 --efi-boot boot/limine/limine-uefi-cd.bin \
		-efi-boot-part --efi-boot-image --protective-msdos-label \
		$(ISODIR) -o $(ISO)
	$(LIMINE_BIN) bios-install $(ISO)

$(TARGET): $(OBJS) $(FONT_OBJECT)
	@mkdir -p $(dir $@)
	ld -m elf_x86_64 -T $(LINKER) -o $@ $^

$(TEST_STAMP):
	@rm -f $(ROOT)/build/.test_*
	@mkdir -p $(dir $@)
	@touch $@

%.o: %.c $(TEST_STAMP)
	$(CC) $(CFLAGS) -o $@ -c $<

%.o: %.s
	$(AS) -o $@ $<

$(FONT_OBJECT):
	make -C $(ROOT)/assets/font x86_64

clean:
	rm -f boot.o $(OBJS) $(TARGET) $(ISO) $(DEPS) $(ROOT)/build/.test_*
	rm -rf $(ISODIR)
	find $(ROOT)/tests \( -name '*.o' -o -name '*.d' \) -delete
	make -C $(ROOT)/assets/font clean
