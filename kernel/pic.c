#include <stdint.h>

/* =========================================================
   PIC PORTS
   ========================================================= */

#define PIC1_COMMAND 0x20
#define PIC1_DATA    0x21

#define PIC2_COMMAND 0xA0
#define PIC2_DATA    0xA1

#define PIC_EOI      0x20


/* =========================================================
   PORT I/O
   ========================================================= */

static inline void outb(
    uint16_t port,
    uint8_t value
)
{
    __asm__ volatile (
        "outb %0, %1"
        :
        : "a"(value), "Nd"(port)
    );
}


static inline uint8_t inb(
    uint16_t port
)
{
    uint8_t value;

    __asm__ volatile (
        "inb %1, %0"
        : "=a"(value)
        : "Nd"(port)
    );

    return value;
}


/* =========================================================
   PIC EOI
   ========================================================= */

void pic_eoi(void)
{
    /*
     * Send EOI to master PIC.
     *
     * IRQ0 and IRQ1 both originate from
     * the master PIC, so this is enough.
     */

    outb(
        PIC1_COMMAND,
        PIC_EOI
    );
}


/* =========================================================
   PIC INIT
   ========================================================= */

void pic_init(void)
{
    uint8_t mask1;
    uint8_t mask2;

    /*
     * Save current masks.
     */

    mask1 = inb(PIC1_DATA);
    mask2 = inb(PIC2_DATA);


    /*
     * ICW1:
     * Begin initialization.
     */

    outb(PIC1_COMMAND, 0x11);
    outb(PIC2_COMMAND, 0x11);


    /*
     * ICW2:
     *
     * Master IRQs:
     * 0-7 -> 32-39
     *
     * Slave IRQs:
     * 8-15 -> 40-47
     */

    outb(PIC1_DATA, 0x20);
    outb(PIC2_DATA, 0x28);


    /*
     * ICW3:
     *
     * Master: slave on IRQ2
     * Slave: cascade identity 2
     */

    outb(PIC1_DATA, 0x04);
    outb(PIC2_DATA, 0x02);


    /*
     * ICW4:
     * 8086 mode.
     */

    outb(PIC1_DATA, 0x01);
    outb(PIC2_DATA, 0x01);


    /*
     * Start with all IRQs masked.
     */

    outb(PIC1_DATA, 0xFF);
    outb(PIC2_DATA, 0xFF);


    /*
     * Enable:
     *
     * IRQ0 = PIT
     * IRQ1 = keyboard
     */

    outb(
        PIC1_DATA,
        0xFC
    );


    /*
     * Keep slave PIC masked for now.
     */

    outb(
        PIC2_DATA,
        0xFF
    );


    /*
     * The old masks are intentionally not restored
     * because we want IRQ0 and IRQ1 enabled.
     */

    (void)mask1;
    (void)mask2;
}