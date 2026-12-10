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
#include <exception_vectors.h>

#define MAIR_VALUE 0x00000000FF440400ULL
#define TCR_VALUE 0x00000005B5103510ULL

#define STACK_SIZE 4

void post_mmu();
void post_stack();

void main(void) {
        
        print("------ EarlyBoot INIT ------\n\n");
        
        uintptr_t       image_base = round_down((uintptr_t)LIP->ImageBase, PAGE_SIZE);
        size_t          image_size = round_up(LIP->ImageSize, PAGE_SIZE);
                
        printf("BASE: 0x%p\nSIZE: %d\n", image_base, image_size);
        
//        printf("WAITING FOR x = true...\n");
//        bool x = false;
//        
//        while (!x) {
//                __asm__ volatile("yield");
//        };
        
        // Step 1. Allocate a bunch of RAM
        uintptr_t malloc_ram_base = alloc_pages(MAX_BLOCK_ALLOCATOR_PAGES);
        
        // Step 2. Enable cmalloc, dont use yet
        enable_cmalloc(malloc_ram_base, MAX_BLOCK_ALLOCATOR_PAGES);
        
        // Step 4: Get Memory Map
        if (EFI_ERROR(refresh_mem_map()))
                printf("Mem Map Init Failed!\n");
        
        uintptr_t stack_base = (uintptr_t)cmalloc(STACK_SIZE);
        uintptr_t stack_top  = stack_base + STACK_SIZE*PAGE_SIZE;
        
        // Step 5: MMU
        printf("START: MAPPING EarlyBoot\n");
        if (!map_pages(image_base, image_base, image_size, (enum PAGE_EXTRA_INFO)(PAGE_EXEC | PAGE_EL1_RW)))
                goto ERR;
        printf("DONE:  MAPPING EarlyBoot\n\n");

        printf("START: MAPPING BLOCK ALLOCATOR\n");
        if (!map_pages(malloc_ram_base, malloc_ram_base, MAX_BLOCK_ALLOCATOR_PAGES*PAGE_SIZE, (enum PAGE_EXTRA_INFO)(PAGE_EL1_RW)))
                goto ERR;
        printf("DONE:  MAPPING BLOCK ALLOCATOR\n\n");

        printf("START: MAPPING UART\n");
        if (!map_pages(0x09000000, 0x09000000, PAGE_SIZE, (enum PAGE_EXTRA_INFO)(PAGE_EL1_RW | PAGE_DEVICE_MMIO)))
                goto ERR;
        printf("DONE:  MAPPING UART\n\n");

        printf("START: MAPPING STACK\n");
        if (!map_pages(stack_base, stack_base , STACK_SIZE*PAGE_SIZE, PAGE_EL1_RW))
                goto ERR;
        printf("DONE:  MAPPING STACK\n\n");
        
        // Step 6: Preload LibFS
        print("START: PRELOAD LibFS\n");
        preload_libfs_init();
        print("DONE:  PRELOAD LibFS\n\n");
        
        // Step 7: ExitBootServices
        printf("START: ExitBootServices\n");
        if (EFI_ERROR(refresh_mem_map()))
                goto ERR;

        if (EFI_ERROR(BS->ExitBootServices(IM, memory_map->map_key)))
                goto ERR;
        print("DONE:  ExitBootServices\n\n");
        
        // Step 8: Stack
        print("START: ENABLE Stack\n");
        enable_stack((void*)stack_top, post_stack);
        
ERR:
        print("Failed Op.");
        HALT();
};

void post_stack() {
        print("DONE:  ENABLE Stack\n\n");
        
        // Step 9: Exception Vectors
        print("START: Install Exception Vectors\n");
        install_exception_vectors();
        print("DONE:  Install Exception Vectors\n\n");
        
        print("START: MMU\n");
        mmu_bs(MAIR_VALUE, TCR_VALUE, get_table_base(), post_mmu);
}

void post_mmu() {
        print("DONE:  MMU\n\n");
        // Step 9: Paxon-Specific-Init
        print("\nReady for Paxon-Specific Init Sequence!\n");
        
        // Last Step: Wait till eternity
        HALT();
};
