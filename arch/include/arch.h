#ifndef ARCH_H
#define ARCH_H

void init_arch(void);

void serial_init(void);
void serial_putc(char c);
void serial_puts(const char *s);

#endif /* ARCH_H */
