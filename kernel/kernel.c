#include <arch.h>
#include <drivers/mem/pmm.h>
#include <int.h>
#include <io.h>
#include <kernel/console.h>
#include <kernel/kstate.h>
#include <shell/shell.h>

KernelState kstate = {0};

void kmain(void) {
	init_arch();
	putsnl("\nWelcome to the Spider Os !\n");

	kernel_shell_run();

	putsnl("Looping...");
	while (1) {
	}
}
