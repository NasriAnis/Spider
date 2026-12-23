#include <arch.h>
#include <drivers/video/display.h>
#include <io.h>
#include <kernel/kstate.h>

static int cur_col = 0;
static int cur_row = 0;

static void putcc(char c, int color) {
	// No usable framebuffer: print to serial instead
	if (kstate.display == NULL) {
		serial_putc(c);
		return;
	}

	if (c == '\n') {
		cur_col = 0;
		cur_row++;
	} else {
		kstate.display->put_cell(cur_col, cur_row, c, color);
		cur_col++;
		if (cur_col >= kstate.display->cols()) {
			cur_col = 0;
			cur_row++;
		}
	}

	if (cur_row >= kstate.display->rows()) {
		kstate.display->scroll();
		cur_row = kstate.display->rows() - 1;
	}
	kstate.display->set_cursor(cur_col, cur_row);
}

static void putsc(char *s, int color) {
	for (int i = 0; s[i]; i++)
		putcc(s[i], color);
}

void putc(char c) {
	putcc(c, COLOR_WHITE);
}

void backspace() {
	if (kstate.display == NULL)
		return;

	if (kstate.display->backspace(cur_row, cur_col)) {
		cur_col -= 1;
		cur_row -= 1;
	} else {
		cur_col -= 1;
	}
}

void puts(char *m) { putsc(m, COLOR_WHITE); }
void eputs(char *m) { putsc(m, COLOR_RED); }
void putsnl(char *m) {
	puts(m);
	putcc('\n', COLOR_WHITE);
}
void eputsnl(char *m) {
	eputs(m);
	putcc('\n', COLOR_RED);
}

void cls(void) {
	if (kstate.display == NULL)
		return;

	kstate.display->clear();
	cur_col = 0;
	cur_row = 0;
}
