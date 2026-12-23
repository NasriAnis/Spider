#ifndef KEYBOARD_H
#define KEYBOARD_H

#include "../../lib/int.h"

void keyboard_on_scancode(unsigned char scancode);
void readline(char *line, size_t max);
char getchar(void);

#endif /* KEYBOARD_H */
