#include "limine.h"
#include <drivers/acpi/acpi.h>
#include <drivers/mem/pmm.h>
#include <drivers/video/fb.h>
#include <int.h>
#include <kernel/kernel.h>
#include <kernel/kstate.h>
#include <limine-protocol/include/limine.h>

#define LIMINE_REVISION 6

__attribute__((used, section(".limine_requests"))) static volatile uint64_t limine_base_revision[] = LIMINE_BASE_REVISION(LIMINE_REVISION);

__attribute__((used, section(".limine_requests"))) static volatile struct limine_memmap_request memmap_request = {
	.id = LIMINE_MEMMAP_REQUEST_ID,
	.revision = 0};

__attribute__((used, section(".limine_requests"))) static volatile struct limine_hhdm_request hhdm_request = {
	.id = LIMINE_HHDM_REQUEST_ID,
	.revision = 0};

__attribute__((used, section(".limine_requests"))) static volatile struct limine_framebuffer_request framebuffer_request = {
	.id = LIMINE_FRAMEBUFFER_REQUEST_ID,
	.revision = 0};

__attribute__((used, section(".limine_requests"))) static volatile struct limine_executable_address_request kaddr_req = {
	.id = LIMINE_EXECUTABLE_ADDRESS_REQUEST_ID,
	.revision = 0};

__attribute__((used, section(".limine_requests"))) static volatile struct limine_rsdp_request xsdp_req = {
	.id = LIMINE_RSDP_REQUEST_ID,
	.revision = 0};

__attribute__((used, section(".limine_requests"))) static volatile struct limine_firmware_type_request firmware_req = {
	.id = LIMINE_FIRMWARE_TYPE_REQUEST_ID,
	.revision = 0};

__attribute__((used, section(".limine_requests_start"))) static volatile uint64_t limine_requests_start[4] = LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests_end"))) static volatile uint64_t limine_requests_end[2] = LIMINE_REQUESTS_END_MARKER;

extern uintptr_t _kernel_start;
extern uintptr_t _kernel_end;

void get_kernel_addr(void) {
	if (kaddr_req.response == NULL) {
		return;
	}
	kstate.kernel_physical_base = kaddr_req.response->physical_base;
	kstate.kernel_virtual_base = kaddr_req.response->virtual_base;
	kstate.kernel_physical_end = kstate.kernel_physical_base + ((uintptr_t)&_kernel_end - (uintptr_t)&_kernel_start);
	kstate.kernel_virtual_end = (uintptr_t)&_kernel_end;
}

void fb_init(void) {
	if (framebuffer_request.response == NULL || framebuffer_request.response->framebuffer_count < 1) {
		return; /* Guard against NULL dereference */
	}

	for (uint64_t i = 0; i < framebuffer_request.response->framebuffer_count; i++) {
		struct limine_framebuffer *framebuffer = framebuffer_request.response->framebuffers[i];

		if (framebuffer->memory_model != LIMINE_FRAMEBUFFER_RGB || framebuffer->bpp != 32) {
			continue;
		}
		init_fb_driver((uintptr_t)framebuffer->address, framebuffer->width, framebuffer->height, framebuffer->pitch);
	}
}

// Only UEFI is supported. Call after fb_init() so the message can be displayed
static void require_uefi(void) {
	if (firmware_req.response != NULL && firmware_req.response->firmware_type == LIMINE_FIRMWARE_TYPE_X86BIOS)
		PANIC("Legacy BIOS is not supported, please boot with UEFI");
}

void mmap_init(void) {
	if (memmap_request.response == NULL || memmap_request.response->entry_count < 1) {
		return; /* Guard against NULL dereference */
	}

	for (uint64_t i = 0; i < memmap_request.response->entry_count; i++) {
		struct limine_memmap_entry *mm_entry = memmap_request.response->entries[i];

		fill_memmap_struct(mm_entry->base, mm_entry->length, mm_entry->type);
	}
}

void hhdm_init(void) {
	if (hhdm_request.response == NULL) {
		return;
	}
	kstate.hhdm_offset = hhdm_request.response->offset;
}

void reclaim_limine_memory(void) {
	for (size_t i = 0; i < kstate.memmap.regions_number; i++) {
		struct entries *e = &kstate.memmap.region[i];
		if (e->type != MEMMAP_BOOTLOADER_RECLAIMABLE)
			continue;

		pmm_free(e->base, e->length);
		e->type = MEMMAP_USABLE;
	}
}

void xsdp_init(void) {
	acpi_parse_tables(&kstate.acpi_tables, xsdp_req.response->address);
}

void limine_parse_responses(void) {
	if (LIMINE_BASE_REVISION_SUPPORTED(limine_base_revision) == 0) {
		return;
	}

	get_kernel_addr();
	fb_init();
	require_uefi();
	mmap_init();
	hhdm_init();
	xsdp_init();
}
