ROOT := $(abspath ../..)
SRC_DIRS := $(ROOT)/kernel $(ROOT)/drivers $(ROOT)/lib $(CURDIR)

# Short output by default, `make V=1` shows the full commands
ifneq ($(V),1)
Q := @
MAKEFLAGS += --no-print-directory
endif

# Path relative to the project root, for messages
rel = $(patsubst $(ROOT)/%,%,$(1))

CC        = gcc
CFLAGS    = -m64 -march=x86-64 -ffreestanding -Wall -Wextra -g \
			-fno-pie -fno-pic -fno-stack-protector \
			-I$(ROOT) -I$(ROOT)/lib -I$(ROOT)/drivers -I$(ROOT)/arch/include \
		 	-I$(ROOT)/arch/amd64/include -I$(ROOT)/deps \
			-MMD -MP -mcmodel=kernel -mno-red-zone -mgeneral-regs-only \
			-fmacro-prefix-map=$(ROOT)/= # __FILE__ relative to the project root
AS        = as -g --64

LINKER := linker.ld

C_SOURCES := $(sort $(shell find $(SRC_DIRS) -name '*.c'))
S_SOURCES := $(sort $(shell find $(SRC_DIRS) -name '*.s'))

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

.PHONY: all run run-serial test gdb debug iso clean

all: $(TARGET)

run: iso
	@echo "  QEMU    $(call rel,$(ISO))"
	$(Q)$(QEMU) $(QEMU_BASE_FLAGS) -s
	$(Q)$(MAKE) clean

# Run in the terminal, without a window. There is no graphics card (-vga none),
# so the kernel prints to serial
run-serial: iso
	@echo "  QEMU    $(call rel,$(ISO)) (press Ctrl+C to quit)"
	$(Q)$(QEMU) $(QEMU_BASE_FLAGS) -vga none -display none -serial stdio -monitor none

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
	$(Q)$(MAKE) clean

iso: $(TARGET) $(LIMINE_BIN)
	@echo "  ISO     $(call rel,$(ISO))"
	$(Q)rm -rf $(ISODIR)
	$(Q)mkdir -p $(ISODIR)/boot/limine $(ISODIR)/EFI/BOOT
	$(Q)cp $(TARGET) $(ISODIR)/boot/spider.elf
	$(Q)cp limine.conf $(ISODIR)/boot/limine/
	$(Q)cp $(LIMINE)/limine-bios.sys $(LIMINE)/limine-bios-cd.bin $(LIMINE)/limine-uefi-cd.bin $(ISODIR)/boot/limine/
	$(Q)cp $(LIMINE)/BOOTX64.EFI $(ISODIR)/EFI/BOOT/
	$(Q)xorriso -as mkisofs $(if $(Q),-quiet) -R -r -J -b boot/limine/limine-bios-cd.bin \
		-no-emul-boot -boot-load-size 4 -boot-info-table -hfsplus \
		-apm-block-size 2048 --efi-boot boot/limine/limine-uefi-cd.bin \
		-efi-boot-part --efi-boot-image --protective-msdos-label \
		$(ISODIR) -o $(ISO)
	$(Q)$(LIMINE_BIN) bios-install $(if $(Q),--quiet) $(ISO)

$(TARGET): $(OBJS) $(FONT_OBJECT)
	@mkdir -p $(dir $@)
	@echo "  LD      $(call rel,$@)"
	$(Q)ld -m elf_x86_64 -T $(LINKER) -o $@ $^

$(TEST_STAMP):
	@rm -f $(ROOT)/build/.test_*
	@mkdir -p $(dir $@)
	@touch $@

%.o: %.c $(TEST_STAMP)
	@echo "  CC      $(call rel,$<)"
	$(Q)$(CC) $(CFLAGS) -o $@ -c $<

%.o: %.s
	@echo "  AS      $(call rel,$<)"
	$(Q)$(AS) -o $@ $<

$(FONT_OBJECT):
	@echo "  FONT    $(call rel,$@)"
	$(Q)$(MAKE) -C $(ROOT)/assets/font x86_64

clean:
	@echo "  CLEAN"
	$(Q)rm -f $(OBJS) $(TARGET) $(ISO) $(DEPS) $(ROOT)/build/.test_*
	$(Q)rm -rf $(ISODIR)
	$(Q)find $(ROOT)/tests \( -name '*.o' -o -name '*.d' \) -delete
	$(Q)$(MAKE) -C $(ROOT)/assets/font clean

# Keep this last: the .d files contain targets, and the first target
# in the file is what a plain `make` builds
-include $(DEPS)
