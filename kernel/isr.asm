BITS 32

global keyboard_handler
global timer_handler

extern keyboard_isr
extern timer_isr

extern pic_eoi


; =========================================================
; KEYBOARD IRQ1
; =========================================================

keyboard_handler:

    pusha

    call keyboard_isr

    call pic_eoi

    popa

    iretd


; =========================================================
; PIT IRQ0
; =========================================================

timer_handler:

    pusha

    call timer_isr

    call pic_eoi

    popa

    iretd