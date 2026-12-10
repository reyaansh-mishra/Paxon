/*
 * stack.h
 * Paxon
 * By Reyaansh Mishra on 09/12/26
 */

#pragma once
#include <base.h>

[[noreturn]] void enable_stack(void* stack_top, function_t jmp_addr);
