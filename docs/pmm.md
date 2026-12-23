# PMM

The physical memory manager in the Spider Operating system uses a bitmap
to tell which memory location is free or in use.

## How everything is set up

**1. Getting the available memory regions:**
Depending the arch specific boot loader gets available memory regions.

**2. Registering the regions:**
For each region, it calls `fill_memmap_struct(uintptr_t addr, uint64_t len, uint64_t type)`. All regions are saved, not only the usable ones: the type tells them apart.

They go into `kstate.memmap`, whose structure is defined in `drivers/mem/memmap.h`:
```
struct entries {
	uintptr_t base;   // region address
	uint64_t length;  // region length
	uint64_t type;    // usable, reserved, framebuffer...
};

struct mem_map {
	uint32_t regions_number;            // how many regions are registered
	uint64_t highest_address;           // highest address in all regions
	struct entries region[MEMMAP_MAX];  // the regions
};
```

There is room for 256 regions (`MEMMAP_MAX`). If the bootloader reports more, the kernel panics.

**3. Initializing the bitmap with the regions information:**
Once all the regions are saved, the kernel calls `pmm_init_regions()`.

It first computes how many bits are needed to cover the memory up to `kstate.memmap.highest_address`, then looks for the first usable region large enough to hold the bitmap.

The bitmap starts completely filled with 1 (everything is marked as busy), and only the usable regions are switched to 0. This is the safe way around: memory that nobody told us about is never given out.

Finally, the first page, the kernel and the bitmap itself are marked as busy again.

## Using the PMM API's

After the bitmap is set up, we can use the PMM API's :
- `uintptr_t pmm_alloc(uint64_t size);`
- `void pmm_free(uintptr_t pointer, uint64_t size);`

`pmm_alloc` returns the physical address of the first page, or 0 if there isn't enough memory. It searches from the start of the bitmap each time and takes the first free space that is large enough.

`pmm_free` needs the size because the bitmap doesn't remember how long each allocation was. It doesn't check for mistakes, so freeing the wrong address silently gives away memory that is still in use.
