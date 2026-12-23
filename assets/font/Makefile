FONT = default8x16.psfu
FONT_OBJECT = font_object.o

ifneq ($(V),1)
Q := @
endif

i386:
	$(Q)objcopy -O elf32-i386 -B i386 -I binary $(FONT) $(FONT_OBJECT)

x86_64:
	$(Q)objcopy -O elf64-x86-64 -I binary $(FONT) $(FONT_OBJECT)

clean:
	$(Q)rm -f $(FONT_OBJECT)
