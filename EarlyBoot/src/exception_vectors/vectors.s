/*
 * vectors.s
 * Paxon
 * By Reyaansh Mishra on 10/12/26
 */

.section .text.vectors, "ax"
.global install_exception_vectors

.extern IRQ_EL1
.extern SYNC_EL1
.extern SERR_EL1

sync_el1:
        mrs x0, elr_el1
        mrs x1, esr_el1
        mrs x2, elr_el1
        mrs x3, far_el1
        b SYNC_EL1
        
serr_el1:
        mrs x0, elr_el1
        mrs x1, esr_el1
        mrs x2, elr_el1
        b SERR_EL1

.balign 2048

el1_vectors:
        /* Current EL with SP_EL0 */
        eret        /* +0x000 */
    
        .balign 0x80
        eret
        // b   IRQ_EL1         /* +0x080 */
    
        .balign 0x80
        eret         /* +0x100 */
    
        .balign 0x80
        eret        /* +0x180 */

        /* Current EL with SP_EL1 */
        .balign 0x80
        b    sync_el1           /* +0x200 */
    
        .balign 0x80
        eret                    /* +0x280 */
    
        .balign 0x80
        eret                    /* +0x300 */
        
        .balign 0x80
        b    serr_el1           /* +0x380 */

        /* Lower EL using AArch64 */
        .balign 0x80
        eret         /* +0x400 */
    
        .balign 0x80
        eret          /* +0x480 */
    
        .balign 0x80
        eret          /* +0x500 */
    
        .balign 0x80
        eret         /* +0x580 */

        /* Lower EL using AArch32 */
        .balign 0x80
        eret         /* +0x600 */
        
        .balign 0x80
        eret          /* +0x680 */
    
        .balign 0x80
        eret          /* +0x700 */
    
        .balign 0x80
        eret            /* +0x780 */

install_exception_vectors:
        msr daifset, #0xf
        adr     x0, el1_vectors
        msr     vbar_el1, x0
        isb
        ret
