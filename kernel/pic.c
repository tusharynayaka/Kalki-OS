#include <stdint.h>

static inline void outb(uint16_t port, uint8_t value)
{
    __asm__ volatile (
        "outb %0, %1"
        :
        : "a"(value), "Nd"(port)
    );
}

void pic_init(void)
{
    /*
     * Start PIC initialization.
     */
    outb(0x20, 0x11);
    outb(0xA0, 0x11);

    /*
     * Remap master PIC:
     * IRQ0-7 -> interrupts 32-39
     */
    outb(0x21, 0x20);

    /*
     * Remap slave PIC:
     * IRQ8-15 -> interrupts 40-47
     */
    outb(0xA1, 0x28);

    /*
     * Tell master PIC that slave is connected to IRQ2.
     */
    outb(0x21, 0x04);

    /*
     * Tell slave PIC its cascade identity.
     */
    outb(0xA1, 0x02);

    /*
     * Set 8086 mode.
     */
    outb(0x21, 0x01);
    outb(0xA1, 0x01);

    /*
     * Enable only IRQ1 (keyboard)
     * on the master PIC.
     */
    outb(0x21, 0xFD);

    /*
     * Disable all slave IRQs.
     */
    outb(0xA1, 0xFF);
}
