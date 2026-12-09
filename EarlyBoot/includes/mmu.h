/*
 * mmu.h
 * Paxon
 * By Reyaansh Mishra on 27/11/26
 */

#pragma once

#include <stdint.h>
#include <base.h>

static inline void write_ttbr0_el1(uint64_t v) { asm volatile("msr ttbr0_el1, %0" :: "r"(v)); }
static inline void write_ttbr1_el1(uint64_t v) { asm volatile("msr ttbr1_el1, %0" :: "r"(v)); }
static inline void write_tcr_el1(uint64_t v)   { asm volatile("msr tcr_el1, %0" :: "r"(v)); }
static inline void write_mair_el1(uint64_t v)  { asm volatile("msr mair_el1, %0" :: "r"(v)); }

[[nodiscard]] static inline uint64_t read_sctlr_el1(void) {
    uint64_t v; asm volatile("mrs %0, sctlr_el1" : "=r"(v)); return v;
}
static inline void write_sctlr_el1(uint64_t v) { asm volatile("msr sctlr_el1, %0" :: "r"(v)); }

[[nodiscard]] static inline uint64_t read_id_aa64mmfr0_el1(void) {
    uint64_t v; asm volatile("mrs %0, id_aa64mmfr0_el1" : "=r"(v)); return v;
}

static inline void isb(void) { asm volatile("isb" ::: "memory"); }
static inline void dsb_sy(void) { asm volatile("dsb sy" ::: "memory"); }
static inline void tlbi_vmalle1(void) { asm volatile("tlbi vmalle1" ::: "memory"); }

[[noreturn]] void mmu_bs(
            uint64_t            mair,
            uint64_t            tcr,
            uint64_t            ttbr0,
            function_t          ptr_to_next_func
);
