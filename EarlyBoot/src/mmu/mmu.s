/*
 * mmu.s
 * Paxon
 * By Reyaansh Mishra on 27/11/26
 */

// Great.

.section .text
.global mmu_bs

.macro cleanup
        dsb sy  // 1. Data Synchronization Barrier
        isb     // 2. Instruction Synchronization Barrier to flush the pipeline
.endm

.macro write_mair
        msr mair_el1, x0
        cleanup
.endm

.macro write_tcr
        msr tcr_el1, x1
        cleanup
.endm

.macro write_ttbr0
        dsb sy
        msr ttbr0_el1, x2
        isb
        tlbi vmalle1is
        dsb sy
        isb
.endm

.macro enable_mmu
        mrs x4, sctlr_el1
        orr x4, x4, #1
        /* LATER
                orr x0, x0, #(1 << 0)
                orr x0, x0, #(1 << 2)
                orr x0, x0, #(1 << 12)
        */
        msr sctlr_el1, x4
        cleanup
.endm

.macro disable_mmu
        mrs x4, sctlr_el1
        bic x4, x4, #1
        msr sctlr_el1, x4
        cleanup
.endm

mmu_bs:
        disable_mmu
        write_mair      // Already in x0
        write_tcr       // Already in x1
        write_ttbr0     // Already in x2
        enable_mmu
        br x3
