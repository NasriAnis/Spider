#include <arch.h>
#include <drivers/mem/pmm.h>
#include <int.h>
#include <io.h>
#include <kernel/console.h>
#include <kernel/logs.h>
#include <shell/shell.h>

KernelState kstate = {0};

void log_kernel_state();

void kmain(void) {
	init_arch();
	putsnl("\nWelcome to the Spider Os !\n");

	kernel_shell_run();

	putsnl("Looping...");
	while (1) {
	}
}
