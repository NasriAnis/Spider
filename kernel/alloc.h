#ifndef ALLOC_H
#define ALLOC_H

#include <int.h>

#define HEAP_START 0xFFFFD00000000000ULL
#define HEAP_SIZE 0xE0000000ULL			  // 3.5 GiB
#define HEAP_MAX (HEAP_START + HEAP_SIZE) // end address
#define ALIGN 16
#define HEAP_MAGIC 0xC0FFEE42

#define ALIGN_UP(x, a) (((x) + (a) - 1) & ~((a) - 1))
#define HDR ALIGN_UP(sizeof(block_t), ALIGN)

void *kmalloc(size_t size);
void kheap_init(void);
void kfree(void *ptr);

#endif /* ALLOC_H */
