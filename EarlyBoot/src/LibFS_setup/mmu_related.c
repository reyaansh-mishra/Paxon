/*
 * mmu_related.c
 * Paxon
 * By Reyaansh Mishra on 09/12/26
 */

#include <memory.h>
#include <terminal.h>
#include <TTs.h>
#include <base.h>

// Gets the memory map, starts the roll
void preload_libfs_init() {
        size_t post_1g_offset_pages = 0;
        size_t pre_1g_offset_pages  = 0;
        
        uint8_t *ptr = (uint8_t *)memory_map->buffer;
        uint8_t *end = ptr + memory_map->size;

        while (ptr < end) {
                efi_memory_descriptor_t *desc = (efi_memory_descriptor_t *)ptr;

//                uint64_t phys_start = desc->PhysicalStart;
//                uint64_t size_bytes = desc->NumberOfPages * EFI_PAGE_SIZE;
//                uint64_t phys_end   = phys_start + size_bytes;

                if (desc->Type == 7) {
                        if (!map_pages(
                                  desc->PhysicalStart,
                                  0x80000000 + (post_1g_offset_pages*PAGE_SIZE),
                                  desc->NumberOfPages*PAGE_SIZE,
                                  (enum PAGE_EXTRA_INFO)(PAGE_EL1_RW | PAGE_EXEC) /* FOR NOW ONLY */
                                       )) {
                                               print("LibFS PreInit: Memory Map Failed!\n");
                                               HALT();
                                       };
                        post_1g_offset_pages += desc->NumberOfPages;
                } else {
                        if (!map_pages(
                                  desc->PhysicalStart,
                                  0x80000000 - (pre_1g_offset_pages*PAGE_SIZE),
                                  desc->NumberOfPages*PAGE_SIZE,
                                  (enum PAGE_EXTRA_INFO)(PAGE_DEVICE_MMIO) /* FOR NOW ONLY */
                                       )) {
                                               print("LibFS PreInit: Memory Map Failed! -1\n");
                                               HALT();
                                       };
                        pre_1g_offset_pages += desc->NumberOfPages;
                };

                // Advance by the firmware-reported descriptor size, NOT sizeof(*desc)
                ptr += memory_map->descriptor_size;
        };
};
