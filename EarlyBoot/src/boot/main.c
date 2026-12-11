`/*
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
#define TCR_VALUE 0x00000005B5903510ULL

#define STACK_SIZE 4

#define LibFS_INIT_FUNC_OFFSET        0x1000

static void    post_mmu();
static void    post_stack();

static struct LOADED_FILE_INFO load_LibFS();
static void                    run_LibFS(void* libfs_addr);
static void*            fix_pe(const uint8_t *file, size_t file_size);

static void*    LibFS_BASE  = nullptr;   // Make sure its in .bss
static void*    LibFS_ENTRY = nullptr;
static size_t   LibFS_SIZE  = 0;

struct LOADED_FILE_INFO {
        void*   buff;
        size_t  size;
};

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
        if (EFI_ERROR(refresh_mem_map())) {
                printf("Mem Map Init Failed!\n");
                goto ERR;
        };
        
        uintptr_t stack_base = (uintptr_t)cmalloc(STACK_SIZE);
        uintptr_t stack_top  = stack_base + STACK_SIZE*PAGE_SIZE;
        
        // Step 5: MMU
        print("START: LOAD LibFS to RAM\n");    // Done to prevent potential overwriting.
        struct LOADED_FILE_INFO info    = load_LibFS();
        LibFS_BASE                      = info.buff;
        LibFS_SIZE                      = info.size;
        if (!LibFS_BASE)
                goto ERR;
        
        LibFS_ENTRY                     = fix_pe(LibFS_BASE, LibFS_SIZE);
        
        print("DONE: LOAD LibFS to RAM\n\n");
        
        // ---------------------------------
        
        printf("START: MAPPING EarlyBoot\n");
        if (!map_pages(image_base, image_base, image_size, (enum PAGE_EXTRA_INFO)(PAGE_EXEC | PAGE_EL1_RW)))
                goto ERR;
        printf("DONE:  MAPPING EarlyBoot\n\n");
        
        // ---------------------------------

        printf("START: MAPPING BLOCK ALLOCATOR\n");
        if (!map_pages(malloc_ram_base, malloc_ram_base, MAX_BLOCK_ALLOCATOR_PAGES*PAGE_SIZE, (enum PAGE_EXTRA_INFO)(PAGE_EL1_RW)))
                goto ERR;
        printf("DONE:  MAPPING BLOCK ALLOCATOR\n\n");
        
        // ---------------------------------

        printf("START: MAPPING UART\n");
        if (!map_pages(0x09000000, 0x09000000, PAGE_SIZE, (enum PAGE_EXTRA_INFO)(PAGE_EL1_RW | PAGE_DEVICE_MMIO)))
                goto ERR;
        printf("DONE:  MAPPING UART\n\n");
        
        // ---------------------------------

        printf("START: MAPPING STACK\n");
        if (!map_pages(stack_base, stack_base , STACK_SIZE*PAGE_SIZE, PAGE_EL1_RW))
                goto ERR;
        printf("DONE:  MAPPING STACK\n\n");
        
        // ------------------------------------------------------------------------------------------------------
        
        // Step 6: Preload LibFS
        print("START: PRELOAD LibFS\n");
        preload_libfs_init();
        print("DONE:  PRELOAD LibFS\n\n");
        
        // ------------------------------------------------------------------------------------------------------
        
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

static void post_stack() {
        print("DONE:  ENABLE Stack\n\n");
        
        // Step 9: Exception Vectors
        print("START: Install Exception Vectors\n");
        install_exception_vectors();
        print("DONE:  Install Exception Vectors\n\n");
        
        print("START: MMU\n");
        mmu_bs(MAIR_VALUE, TCR_VALUE, get_table_base(), post_mmu);
}

static void post_mmu() {
        print("DONE:  MMU\n");
        // Step 9: Paxon-Specific-Init
        print("\nReady for Paxon-Specific Init Sequence!\n");
        run_LibFS(LibFS_ENTRY);

        // Last Step: Wait till eternity
        HALT();
};

// AI made, edited by me
static struct LOADED_FILE_INFO load_LibFS() {
        FILE *f;
        long size;
        uint8_t *buffer;

        // 1. Open the file from the boot volume (relative to the ESP root)
        f = fopen("\\EFI\\Paxon\\LibFS", "r");
        if (!f) {
                fprintf(stderr, "Failed to open file\n");
                return (struct LOADED_FILE_INFO){nullptr, 0};
        }

        // 2. Determine the file size
        fseek(f, 0, SEEK_END);
        size = ftell(f);
        fseek(f, 0, SEEK_SET);

        if (size <= 0) {
                fprintf(stderr, "File is empty or size could not be read\n");
                fclose(f);
                return (struct LOADED_FILE_INFO){nullptr, 0};
        }

        // 3. Allocate RAM for the file (uses UEFI AllocatePool under the hood)
        buffer = (uint8_t *)malloc(size);
        if (!buffer) {
                fprintf(stderr, "Out of memory\n");
                fclose(f);
                return (struct LOADED_FILE_INFO){nullptr, 0};
        }

        // 4. Read the file into RAM
        if (fread(buffer, 1, size, f) != (size_t)size) {
                fprintf(stderr, "Failed to read entire file\n");
                free(buffer);
                fclose(f);
                return (struct LOADED_FILE_INFO){nullptr, 0};
        }

        // 5. Close the file handle
        fclose(f);
        print("Loaded %d bytes into RAM at %p\n", size, (void *)buffer);
        
        return (struct LOADED_FILE_INFO){buffer, size};
}

static inline uint16_t rd16(const uint8_t *p) { return p[0] | (p[1] << 8); }
static inline uint32_t rd32(const uint8_t *p) { return rd16(p) | ((uint32_t)rd16(p + 2) << 16); }

// Returns entry point, or nullptr. Image is placed at a page-aligned base.
static void* fix_pe(const uint8_t *file, size_t file_size) {
        if (file_size < 0x40 || file[0] != 'M' || file[1] != 'Z') return nullptr;

        uint32_t        pe  = rd32(file + 0x3C);
        const uint8_t   *c  = file + pe + 4;            // COFF header
        uint16_t        nsec    = rd16(c + 2);
        uint16_t        optsz   = rd16(c + 16);
        const uint8_t   *opt    = c + 20;
        uint32_t        entry   = rd32(opt + 16);       // AddressOfEntryPoint
        uint32_t        img_sz  = rd32(opt + 56);       // SizeOfImage
        uint32_t        hdr_sz  = rd32(opt + 60);       // SizeOfHeaders

        size_t          pages = round_up(img_sz, PAGE_SIZE) / PAGE_SIZE;
        uint8_t         *base = (uint8_t *)alloc_pages(pages);
        if (!base) return nullptr;
        memset(base, 0, pages * PAGE_SIZE);
        memcpy(base, file, hdr_sz);

        const uint8_t *sh = opt + optsz;                // section table
        for (int i = 0; i < nsec; i++, sh += 40) {
                uint32_t vsize = rd32(sh + 8);
                uint32_t va    = rd32(sh + 12);
                uint32_t rsize = rd32(sh + 16);
                uint32_t raw   = rd32(sh + 20);
                uint32_t n     = rsize < vsize ? rsize : vsize;
                if (raw && n) memcpy(base + va, file + raw, n);
        }

        map_pages((uintptr_t)base, (uintptr_t)base, pages * PAGE_SIZE,
                  (enum PAGE_EXTRA_INFO)(PAGE_EL1_RW | PAGE_EXEC));
        return base + entry;
}

// Made by me
[[noreturn]] static void run_LibFS(void* libfs_addr) {
        print("JUMPING INTO LibFS, addr+offset = %p\n", libfs_addr);
        __asm__ volatile("br %0" : : "r"(libfs_addr));
        HALT();
};

`
