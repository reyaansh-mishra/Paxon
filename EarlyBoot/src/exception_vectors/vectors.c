/*
 * vectors.c
 * Paxon
 * By Reyaansh Mishra on 10/12/26
 */

#include <exception_vectors.h>
#include <terminal.h>

[[noreturn]] void SYNC_EL1(uintptr_t PC, uintptr_t ESR,
                           uintptr_t ELR, uintptr_t SPSR,
                           uintptr_t PSTATE)
{
        print("FATAL: Synchronous Exception\n");
        print("PC: %p\n", PC);
        print("ESR: %p\n", ESR);
        print("ELR: %p\n", ELR);

        while (1)
                __asm__ volatile("wfe");
};

[[noreturn]] void SERR_EL1(uintptr_t PC, uintptr_t ESR, uintptr_t ELR, uintptr_t SPSR, uintptr_t PSTATE) {
        print("FATAL: Synchronous Exception\n");
        print("PC: %p\n", PC);
        print("ESR: %p\n", ESR);
        print("ELR: %p\n", ELR);

        while (1)
                __asm__ volatile("wfe");
};

