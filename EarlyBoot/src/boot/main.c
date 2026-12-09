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
        
        // Step 3: Open all required bins and map them
                // NOTHING YET
        
        // Step 4: Get Memory Map
        if (EFI_ERROR(refresh_mem_map()))
                printf("Mem Map Init Failed!\n");
        else
                printf("Mem Map Inited!\n");
        
        uintptr_t stack_base = (uintptr_t)cmalloc(STACK_SIZE);
        uintptr_t stack_top  = stack_base + STACK_SIZE*PAGE_SIZE;
        
        // Step 5: MMU
        printf("\nMAPPING EarlyBoot NOW!\n");
        printf("%d\n", map_pages(image_base, image_base, image_size, (enum PAGE_EXTRA_INFO)(PAGE_EXEC | PAGE_EL1_RW)));

        printf("\nMAPPING BLOCK ALLOCATOR NOW!\n");
        printf("%d\n", map_pages(malloc_ram_base, malloc_ram_base, MAX_BLOCK_ALLOCATOR_PAGES*PAGE_SIZE, (enum PAGE_EXTRA_INFO)(PAGE_EL1_RW)));

        printf("\nMAPPING UART...\n");
        printf("%d\n", map_pages(0x09000000, 0x09000000, PAGE_SIZE, (enum PAGE_EXTRA_INFO)(PAGE_EL1_RW | PAGE_DEVICE_MMIO)));

        printf("\nMAPPING STACK\n");
        printf("%d\n\n", map_pages(stack_base, stack_base , STACK_SIZE*PAGE_SIZE, PAGE_EL1_RW));
        
        printf("ExitBootServices\n");
        refresh_mem_map();
        BS->ExitBootServices(IM, memory_map->map_key);
        print("EXITED BOOT SERVICES!!!\n");
        
        print("Starting Stack\n");
        enable_stack((void*)stack_top, post_stack);
};

void post_stack() {
        print("MMU BS!!\n");
        mmu_bs(MAIR_VALUE, TCR_VALUE, get_table_base(), post_mmu);
}

void post_mmu() {
        // Step 6: FUCK WHAT
        print("Ready for Paxon-Specific Init Sequence!\n");
        print("PRELOAD LIBFS!!\n");
        preload_libfs_init();
        
        
        // Last Step: Wait till eternity
        while (true)
                asm __volatile__ ("yield");
};
