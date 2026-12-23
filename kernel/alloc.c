#include "alloc.h"
#include <arch/amd64/include/paging.h>
#include <drivers/mem/pmm.h>
#include <int.h>
#include <kernel/kernel.h>

typedef struct block {
	uint32_t magic; // catches corruption and double frees
	uint32_t free;
	size_t size; // usable bytes after the header
	struct block *next;
	struct block *prev;
} block_t;

static block_t *heap_head = NULL;
static uintptr_t heap_end = HEAP_START; // first unmapped address

// TODO: Add checks for heap grow errors
static int heap_grow(size_t bytes) {
	size_t pages = ALIGN_UP(bytes, HEAP_PAGE_SIZE) / HEAP_PAGE_SIZE;
	if (heap_end + pages * HEAP_PAGE_SIZE > HEAP_MAX)
		return -1;

	for (size_t i = 0; i < pages; i++) {
		uintptr_t phys = pmm_alloc(HEAP_PAGE_SIZE);
		if (!phys)
			return -1;
		vmm_map_range(
			phys_to_virt(read_cr3() & PTE_ADDR),
			heap_end, phys,
			HEAP_PAGE_SIZE, PTE_P | PTE_RW | PTE_NX);
		heap_end += HEAP_PAGE_SIZE;
	}
	return 0;
}

void kheap_init(void) {
	if (heap_grow(16 * HEAP_PAGE_SIZE)) { // start with 64 KiB
		PANIC("Kernel error: cant initialize the heap");
	}
	heap_head = (block_t *)HEAP_START;
	heap_head->magic = HEAP_MAGIC;
	heap_head->free = 1;
	heap_head->size = (heap_end - HEAP_START) - HDR;
	heap_head->next = heap_head->prev = NULL;
}

static void split(block_t *b, size_t size) {
	if (b->size >= size + HDR + ALIGN) { // leftover
		block_t *n = (block_t *)((uint8_t *)b + HDR + size);
		n->magic = HEAP_MAGIC;
		n->free = 1;
		n->size = b->size - size - HDR;
		n->next = b->next;
		n->prev = b;
		if (b->next)
			b->next->prev = n;
		b->next = n;
		b->size = size;
	}
}

void *kmalloc(size_t size) {
	if (!size)
		return NULL;

	if (!size || size > HEAP_MAX - HEAP_START)
		return NULL;

	size = ALIGN_UP(size, ALIGN);

	block_t *b = heap_head, *last = NULL;
	for (; b; last = b, b = b->next)
		if (b->free && b->size >= size)
			break;

	if (!b) { // nothing fits, so grow
		uintptr_t old_end = heap_end;
		if (heap_grow(size + HDR) < 0)
			return NULL;

		if (last->free) { // extend the last free block
			last->size += heap_end - old_end;
			b = last;
		} else { // new block in the new pages
			b = (block_t *)old_end;
			b->magic = HEAP_MAGIC;
			b->free = 1;
			b->size = (heap_end - old_end) - HDR;
			b->prev = last;
			b->next = NULL;
			last->next = b;
		}
	}

	split(b, size);
	b->free = 0;
	return (uint8_t *)b + HDR;
}

void kfree(void *ptr) {
	if (!ptr)
		return;
	block_t *b = (block_t *)((uint8_t *)ptr - HDR);
	if (b->magic != HEAP_MAGIC || b->free) {
		PANIC("kfree: bad pointer or double free");
		return;
	}
	b->free = 1;

	if (b->next && b->next->free) { // merge with the next block
		b->size += HDR + b->next->size;
		b->next = b->next->next;
		if (b->next)
			b->next->prev = b;
	}
	if (b->prev && b->prev->free) { // merge with the previous block
		b->prev->size += HDR + b->size;
		b->prev->next = b->next;
		if (b->next)
			b->next->prev = b->prev;
	}
}
