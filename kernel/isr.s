.section .text

.globl keyboard_handler
.globl timer_handler

.extern keyboard_isr
.extern timer_isr
.extern pic_eoi

/* =========================================================
   KEYBOARD IRQ1
   ========================================================= */

keyboard_handler:

    pusha

    call keyboard_isr

    call pic_eoi

    popa

    iret

/* =========================================================
   PIT TIMER IRQ0
   ========================================================= */

timer_handler:

    pusha

    call timer_isr

    call pic_eoi

    popa

    iret

.section .note.GNU-stack,"",@progbits
