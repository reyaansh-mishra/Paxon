/*
 * base.h
 * LibFS
 * By Reyaansh Mishra on 09/12/26
 */

#pragma once

typedef void (*function_t)(void);

[[noreturn]] static inline void HALT() {
        while (true)
                __asm__ volatile("yield");
};
