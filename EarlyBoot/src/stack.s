/*
 * stack.s
 * Paxon
 * By Reyaansh Mishra on 09/12/26
 */

.section .text
.global enable_stack

/*
   x0: Stack TOP, 16 byte aligned
   x1: Function to Jump to
*/

enable_stack:
        mov sp, x0
        br x1
        
