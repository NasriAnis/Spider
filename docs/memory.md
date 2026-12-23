# Memory

Memory is managed in three layers, each built on the one below:

| Layer | What it does | Where |
|---|---|---|
| Kernel heap | Gives out memory of any size, with `kmalloc()` and `kfree()` | `kernel/alloc.c` |
| Paging | Decides which physical page is behind each virtual address | `arch/amd64/cpu/paging.c` |
| Physical memory manager (PMM) | Keeps track of which pages of RAM are free | `drivers/mem/pmm.c` |

If you just need some memory in the kernel, use `kmalloc()`. The other two are for code that works with pages directly.

## Physical and virtual addresses

A **physical** address is a real location in RAM. A **virtual** address is what the code uses. The CPU translates one into the other using the page tables, so once paging is on, a physical address can't be used as a pointer.

To get around this, all the memory listed in the memory map (except bad RAM) is also mapped at a fixed offset, called the *higher half direct map*, or HHDM. Reaching a physical address then only takes an addition:

```c
void *virt = phys_to_virt(phys);      // phys + kstate.hhdm_offset
uintptr_t phys = virt_to_phys(virt);  // the opposite
```

These two functions only work for HHDM addresses. The kernel image is mapped somewhere else, so to get the physical address of a kernel function or global variable, use `KPHYS()` from `kernel/kernel.h`.

## Where things are

| Virtual address | What is there |
|---|---|
| `0x0000000000000000` and up | Lower half: empty for now, reserved for processes |
| `kstate.hhdm_offset` (chosen by Limine, usually `0xFFFF800000000000`) | The HHDM |
| `0xFFFFD00000000000` | The kernel heap, up to 3.5 GiB |
| `0xFFFFFFFF80000000` | The kernel itself |

## Physical memory manager

The PMM works with 4 KiB pages and uses a bitmap, with one bit per page: `0` for free and `1` for used.

```c
uintptr_t phys = pmm_alloc(PAGE_SIZE);  // returns 0 if there is no memory left
pmm_free(phys, PAGE_SIZE);
```

`pmm_alloc()` returns a **physical** address, and the pages are not cleared. The size is rounded up to whole pages, and they are always next to each other in RAM. How the bitmap is built is explained in [its own page](pmm.md).

## Paging

`setup_kernel_paging()` replaces Limine's page tables with ours. It maps the HHDM, then each part of the kernel with only the permissions it needs:

| Part | Permissions |
|---|---|
| Code (`.text`) | Read and execute |
| Constants (`.rodata`) | Read only |
| Data (`.data`, `.bss`) | Read and write |

This way, a bug that writes over the kernel's code, or jumps into its data, causes a page fault right away instead of a strange crash later.

To map memory yourself:

```c
arch_map_kernel(virt, phys, length, VM_WRITE);
```

This adds a mapping to the kernel's address space. Pages are read-only by default: `VM_WRITE` makes them writable, and `VM_EXEC` allows running code from them.

### Memory for the page tables

Page tables need memory too: about 2 MiB for each GiB that is mapped. Asking the PMM for every single table would be slow, because it searches its bitmap each time. Instead, `init_preallocated_memory()` reads the memory map at boot and reserves enough for all of them at once. Getting a new table is then just a matter of moving a pointer.

When this memory runs out, for example after creating many address spaces, `alloc_table()` gets 64 more pages from the PMM and continues.

### Address spaces

Each process will have its own address space. The functions for this already exist, but only the tests use them for now:

- `as_create()` makes a new address space. The lower half is empty and the upper half is shared with the kernel.
- `as_map_user()` maps new, zeroed pages that user mode can access.
- `as_virt_to_phys()` finds the physical address behind a virtual one. The page must be mapped, because the function doesn't check.

## Kernel heap

```c
char *name = kmalloc(32);
if (name == NULL)
	return;  // out of memory

kfree(name);
```

The heap is a linked list of blocks. Each block starts with a small header that holds its size and whether it is free.

- **`kmalloc()`** takes the first free block that is big enough and splits it if there is space left over. If nothing fits, the heap grows by asking the PMM for more pages. Addresses are aligned to 16 bytes, and the memory is not cleared.
- **`kfree()`** marks the block as free and merges it with its free neighbours, so memory doesn't end up cut into tiny pieces. It panics if you free something twice or pass it a bad pointer.

## Known limits

- When `kmalloc()` fails halfway through growing the heap, the pages it already took are lost.
- The allocators have no locks. They must not be used from an interrupt handler.
