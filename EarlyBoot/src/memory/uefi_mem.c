/*
 * uefi_mem.c
 * Paxon
 * By Reyaansh Mishra on 26/11/26
 */

#include <uefi.h>
#include <memory.h>

static efi_memory_map_t memory_map_storage      = {0};
efi_memory_map_t* memory_map                    = &memory_map_storage;

efi_status_t refresh_mem_map() {
        efi_status_t    status;
        uintn_t         MemMapSize = 0;
        uintn_t         MapKey     = 0;
        uintn_t         DescriptorSize = sizeof(efi_memory_descriptor_t);
        uint32_t        DescriptorVersion = EFI_MEMORY_DESCRIPTOR_VERSION;

        efi_memory_descriptor_t *MemoryMap = NULL;

        status = BS->GetMemoryMap(
                        &MemMapSize,
                        MemoryMap,
                        &MapKey,
                        &DescriptorSize,
                        &DescriptorVersion
                );

        if (status != EFI_BUFFER_TOO_SMALL) return status;

        // Allocate extra space for additional descriptors.
        MemMapSize += 2 * DescriptorSize;

        status = BS->AllocatePool(
                        EfiLoaderData,
                        MemMapSize,
                        (void **)&MemoryMap
                );

        if (EFI_ERROR(status)) return status;

        status = BS->GetMemoryMap(
                        &MemMapSize,
                        MemoryMap,
                        &MapKey,
                        &DescriptorSize,
                        &DescriptorVersion
                );

        if (EFI_ERROR(status)) {
                BS->FreePool(MemoryMap);
                return status;
        }

        memory_map->buffer             = MemoryMap;
        memory_map->size               = MemMapSize;
        memory_map->descriptor_size    = DescriptorSize;
        memory_map->descriptor_version = DescriptorVersion;
        memory_map->map_key            = MapKey;

        return EFI_SUCCESS;
}
