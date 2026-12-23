#include "display.h"
#include <kernel/kstate.h>

void register_display_driver(struct display_driver *driver) {
	kstate.display = driver;
}