/*
 * exception_vectors.h
 * Paxon
 * By Reyaansh Mishra on 10/12/26
 */

#include <stdint.h>

void install_exception_vectors();

[[noreturn]] void SYNC_EL1(uintptr_t PC, uintptr_t ESR, uintptr_t ELR, uintptr_t SPSR, uintptr_t PSTATE);
[[noreturn]] void SERR_EL1(uintptr_t PC, uintptr_t ESR, uintptr_t ELR, uintptr_t SPSR, uintptr_t PSTATE);
