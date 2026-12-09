/*
 * build_tables.cpp
 * Paxon
 * By Reyaansh Mishra on 26/11/26
 */

#include "descriptors/descriptors.hpp"

extern "C" {
        #include <memory.h>
        #include "translation_tables.h"
        #include <utils.h>
        #include <terminal.h>
};

TABLE_DESCRIPTOR __attribute__((aligned(PAGE_SIZE))) L0_table[512];

static TABLE_DESCRIPTOR* get_next_table_for(TABLE_DESCRIPTOR* descriptor) {
        if (!descriptor->is_active()) {
                descriptor->init();
                descriptor->activate((uintptr_t)cmalloc(1));
        } else if (!descriptor->is_table())
                return NULL;
        
        return (TABLE_DESCRIPTOR*)descriptor->get_next_table();
};


static bool setup_l3(uintptr_t phy, uintptr_t virt, struct PAGE_DESCRIPTOR_INFO perms) {
        uintptr_t           l0_bits     = get_bits(virt, 47, 39);
        uintptr_t           l1_bits     = get_bits(virt, 38, 30);
        uintptr_t           l2_bits     = get_bits(virt, 29, 21);
        uintptr_t           l3_bits     = get_bits(virt, 20, 12);
        
        TABLE_DESCRIPTOR* L1 = get_next_table_for(&L0_table[l0_bits]);
        if (L1 == NULL)
                return false;

        TABLE_DESCRIPTOR* L2 = get_next_table_for(&L1[l1_bits]);
        if (L2 == NULL)
                return false;
        
        PAGE_DESCRIPTOR*  L3_table = (PAGE_DESCRIPTOR*)get_next_table_for(&L2[l2_bits]);
        if (L3_table == NULL)
                return false;
        
        PAGE_DESCRIPTOR* L3 = &L3_table[l3_bits];
        
        if (L3->is_active())
                return true;   // same mapping = fine, else conflict
        L3->init();
        if (!L3->activate(perms, phy))
                return false;
        return true;
};

static bool setup_l2(uintptr_t phy, uintptr_t virt, struct PAGE_DESCRIPTOR_INFO perms) {
        uintptr_t           l0_bits     = get_bits(virt, 47, 39);
        uintptr_t           l1_bits     = get_bits(virt, 38, 30);
        uintptr_t           l2_bits     = get_bits(virt, 29, 21);

        TABLE_DESCRIPTOR* L1 = get_next_table_for(&L0_table[l0_bits]);
        if (L1 == NULL)
                return false;

        PAGE_DESCRIPTOR* L2_table = (PAGE_DESCRIPTOR*)get_next_table_for(&L1[l1_bits]);
        if (L2_table == NULL)
                return false;
        
        PAGE_DESCRIPTOR* L2 = &L2_table[l2_bits];
        
        if (L2->is_active())
                return true;   // same mapping = fine, else conflict
        L2->init();
        if (!L2->activate(perms, phy))
                return false;
        return true;
};

static bool setup_l1(uintptr_t phy, uintptr_t virt, struct PAGE_DESCRIPTOR_INFO perms) {
        uintptr_t           l0_bits     = get_bits(virt, 47, 39);
        uintptr_t           l1_bits     = get_bits(virt, 38, 30);

        PAGE_DESCRIPTOR* L1_table = (PAGE_DESCRIPTOR*)get_next_table_for(&L0_table[l0_bits]);
        if (L1_table == NULL) {
                print("L1 Table NULL!\n");
                return false;
        };

        PAGE_DESCRIPTOR* L1 = &L1_table[l1_bits];
        
        if (L1->is_active())
                return true;   // same mapping = fine, else conflict
        
        L1->init();
        if (!L1->activate(perms, phy))
                return false;
        return true;
};

extern "C" bool map_pages_1G(uintptr_t phy, uintptr_t virt, struct PAGE_DESCRIPTOR_INFO page_info) {       /* BLOCK hehe */
        return setup_l1(phy, virt, page_info);
};

extern "C" bool map_pages_2M(uintptr_t phy, uintptr_t virt, struct PAGE_DESCRIPTOR_INFO page_info) {       /* BLOCK hehe */
        return setup_l2(phy, virt, page_info);
};

extern "C" bool map_pages_4K(uintptr_t phy, uintptr_t virt, struct PAGE_DESCRIPTOR_INFO page_info) {       /* BLOCK hehe */
        return setup_l3(phy, virt, page_info);
};

uintptr_t get_table_base() {
        return (uintptr_t)L0_table;
};
