/*
 * vectors.s
 * Paxon
 * By Reyaansh Mishra on 10/12/26
 */

.section .text.vectors, "ax"
.balign 2048
.global install_exception_vectors

.extern IRQ_EL1
.extern SYNC_EL1
.extern SERR_EL1

sync_el1:
        mrs x0, elr_el1
        mrs x1, esr_el1
        mrs x2, elr_el1
        mrs x3, spsr_el1
        mrs x4, nzcv
        b SYNC_EL1
        
serr_el1:
        mrs x0, elr_el1
        mrs x1, esr_el1
        mrs x2, elr_el1
        mrs x3, spsr_el1
        mrs x4, nzcv
        b SERR_EL1

el1_vectors:
        /* Current EL with SP_EL0 */
//        b   SYNC_EL1        /* +0x000 */
    
        .balign 0x80
        eret
        // b   IRQ_EL1         /* +0x080 */
    
        .balign 0x80
//        b   fiq_el1_sp0         /* +0x100 */
    
        .balign 0x80
//        b   SERR_EL1        /* +0x180 */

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
//        b   sync_el0_64         /* +0x400 */
    
        .balign 0x80
//        b   irq_el0_64          /* +0x480 */
    
        .balign 0x80
//        b   fiq_el0_64          /* +0x500 */
    
        .balign 0x80
//        b   serr_el0_64         /* +0x580 */

        /* Lower EL using AArch32 */
        .balign 0x80
//        b   sync_el0_32         /* +0x600 */
        
        .balign 0x80
//        b   irq_el0_32          /* +0x680 */
    
        .balign 0x80
//        b   fiq_el0_32          /* +0x700 */
    
        .balign 0x80
//        b   serr_el0_32         /* +0x780 */

install_exception_vectors:
        adr     x0, el1_vectors
        msr     vbar_el1, x0
        isb
        ret
