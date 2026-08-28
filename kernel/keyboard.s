.global keyboard_handler
.extern keyboard_isr

keyboard_handler:
    pusha
    call keyboard_isr

    mov $0x20, %al
    out %al, $0x20

    popa
    iret

/* Fix executable stack linker warning */
.section .note.GNU-stack,"",@progbits
