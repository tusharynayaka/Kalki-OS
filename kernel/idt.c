#include <stdint.h>

#define IDT_ENTRIES 256

#define IRQ0_VECTOR 32
#define IRQ1_VECTOR 33

/* =========================================================
   IDT ENTRY
   ========================================================= */

struct IDTEntry
{
    uint16_t offset_low;
    uint16_t selector;
    uint8_t  zero;
    uint8_t  type_attr;
    uint16_t offset_high;
} __attribute__((packed));


/* =========================================================
   IDT POINTER
   ========================================================= */

struct IDTPointer
{
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));


/* =========================================================
   IDT TABLE
   ========================================================= */

static struct IDTEntry idt[IDT_ENTRIES];

static struct IDTPointer idt_pointer;


/* =========================================================
   ISR FUNCTIONS
   ========================================================= */

/*
 * These are C functions called by the assembly ISR stubs.
 */

extern void keyboard_isr(void);
extern void timer_isr(void);


/*
 * Assembly wrappers.
 *
 * These must be implemented in your ISR assembly file.
 */

extern void keyboard_handler(void);
extern void timer_handler(void);


/* =========================================================
   IDT SET GATE
   ========================================================= */

static void idt_set_gate(
    int number,
    uint32_t handler
)
{
    idt[number].offset_low =
        (uint16_t)(handler & 0xFFFF);

    /*
     * 0x08 = kernel code segment.
     */
    idt[number].selector = 0x08;

    idt[number].zero = 0;

    /*
     * 0x8E:
     *
     * Present
     * Ring 0
     * 32-bit interrupt gate
     */
    idt[number].type_attr = 0x8E;

    idt[number].offset_high =
        (uint16_t)((handler >> 16) & 0xFFFF);
}


/* =========================================================
   IDT INIT
   ========================================================= */

void idt_init(void)
{
    /*
     * Clear IDT.
     */

    for (int i = 0; i < IDT_ENTRIES; i++)
    {
        idt[i].offset_low = 0;
        idt[i].selector = 0;
        idt[i].zero = 0;
        idt[i].type_attr = 0;
        idt[i].offset_high = 0;
    }


    /*
     * IRQ0 = PIT timer.
     *
     * PIC should be remapped so:
     *
     * IRQ0 -> INT 32
     * IRQ1 -> INT 33
     */

    idt_set_gate(
        IRQ0_VECTOR,
        (uint32_t)timer_handler
    );


    /*
     * IRQ1 = keyboard.
     */

    idt_set_gate(
        IRQ1_VECTOR,
        (uint32_t)keyboard_handler
    );


    /*
     * IDT descriptor.
     */

    idt_pointer.limit =
        sizeof(idt) - 1;

    idt_pointer.base =
        (uint32_t)&idt;


    /*
     * Load IDT.
     */

    __asm__ volatile (
        "lidtl (%0)"
        :
        : "r"(&idt_pointer)
    );
}