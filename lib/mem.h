#ifndef MEM_H
#define MEM_H

#include <int.h>

void memset(void *dest, uint8_t val, uint32_t len);
void *memcpy(void *dest, const void *src, size_t n);
void *memmove(void *dest, const void *src, size_t n);

#endif /* MEM_H */
