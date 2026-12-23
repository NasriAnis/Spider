#include <arch.h>
#include <drivers/mem/pmm.h>
#include <int.h>
#include <io.h>
#include <kernel/console.h>
#include <kernel/kstate.h>

KernelState kstate = {0};

void kmain(void) {
	init_arch();
	putsnl("\nWelcome to the Spider Os !\n");

	// Nothing left to do: _start halts the CPU when we return
}
