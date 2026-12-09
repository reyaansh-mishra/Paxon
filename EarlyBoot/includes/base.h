/*
 * base.h
 * Paxon
 * By Reyaansh Mishra on 09/12/26
 */

#pragma once

typedef void (*function_t)(void);

static inline void HALT() {
        while (true)
                __asm__ volatile("yield");
};
