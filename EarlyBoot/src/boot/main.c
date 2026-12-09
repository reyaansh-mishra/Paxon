/*
 * src/boot/main.c
 * By Reyaansh Mishra
 */

#include <uefi.h>
#include <memory.h>
#include <TTs.h>
#include <utils.h>
#include <mmu.h>
#include <terminal.h>
#include <stack.h>
#include <libfs.h>

#define MAIR_VALUE 0x00000000FF440400ULL
#define TCR_VALUE 0x00000005B5103510ULL

#define STACK_SIZE 4

void post_mmu();
void post_stack();

void main(void) {
        uintptr_t       image_base = round_down((uintptr_t)LIP->ImageBase, PAGE_SIZE);
        size_t          image_size = round_up(LIP->ImageSize, PAGE_SIZE);
                
        printf("BASE: 0x%p\nSIZE: %d\n", image_base, image_size);
        
        printf("WAITING FOR x = true...\n");
//        bool x = false;
//        
//        while (!x) {
//                __asm__ volatile("yield");
//        };
        
        // Step 1. Allocate a bunch of RAM
        uintptr_t malloc_ram_base = alloc_pages(MAX_BLOCK_ALLOCATOR_PAGES);
        printf("malloc_ram_base: %p", malloc_ram_base);
        
        // Step 2. Enable cmalloc, dont use yet
        enable_cmalloc(malloc_ram_base, MAX_BLOCK_ALLOCATOR_PAGES);
        
        // Step 4: Get Memory Map
        if (EFI_ERROR(refresh_mem_map()))
                printf("Mem Map Init Failed!\n");
        else
                printf("Mem Map Inited!\n");
        
        uintptr_t stack_base = (uintptr_t)cmalloc(STACK_SIZE);
        uintptr_t stack_top  = stack_base + STACK_SIZE*PAGE_SIZE;
        
        // Step 5: MMU
        printf("\nSTART: MAPPING EarlyBoot\n");
        if (!map_pages(image_base, image_base, image_size, (enum PAGE_EXTRA_INFO)(PAGE_EXEC | PAGE_EL1_RW)))
                goto ERR;
                

        printf("\nSTART: MAPPING BLOCK ALLOCATOR\n");
        if (!map_pages(malloc_ram_base, malloc_ram_base, MAX_BLOCK_ALLOCATOR_PAGES*PAGE_SIZE, (enum PAGE_EXTRA_INFO)(PAGE_EL1_RW)))
                goto ERR;

        printf("\nSTART: MAPPING UART\n");
        if (!map_pages(0x09000000, 0x09000000, PAGE_SIZE, (enum PAGE_EXTRA_INFO)(PAGE_EL1_RW | PAGE_DEVICE_MMIO)))
                goto ERR;

        printf("\nSTART: MAPPING STACK\n");
        if (!map_pages(stack_base, stack_base , STACK_SIZE*PAGE_SIZE, PAGE_EL1_RW))
                goto ERR;
        
        // Step 6: Preload LibFS
        print("\nSTART: PRELOAD LIBFS!!\n");
        preload_libfs_init();
        
        // Step 7: ExitBootServices
        printf("\nSTART: ExitBootServices\n");
        if (EFI_ERROR(refresh_mem_map()))
                goto ERR;

        if (!EFI_ERROR(BS->ExitBootServices(IM, memory_map->map_key)))
                goto ERR;
        print("DONE: ExitBootServices\n");
        
        // Step 8: Stack
        print("\nSTART: Stack\n");
        enable_stack((void*)stack_top, post_stack);
        
ERR:
        print("Failed Op.");
        HALT();
};

void post_stack() {
        print("\nDONE: Stack\n");
        print("\nSTART: MMU\n");
        mmu_bs(MAIR_VALUE, TCR_VALUE, get_table_base(), post_mmu);
}

void post_mmu() {
        // Step 9: Paxon-Specific-Init
        print("Ready for Paxon-Specific Init Sequence!\n");
        
        // Last Step: Wait till eternity
        HALT();
};
