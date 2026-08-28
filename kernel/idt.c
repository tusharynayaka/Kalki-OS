#include <stdint.h>

#define IDT_ENTRIES 256

struct IDTEntry
{
    uint16_t offset_low;
    uint16_t selector;
    uint8_t zero;
    uint8_t type_attr;
    uint16_t offset_high;
} __attribute__((packed));

struct IDTPointer
{
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

static struct IDTEntry idt[IDT_ENTRIES];
static struct IDTPointer idt_pointer;

extern void keyboard_handler(void);

static void idt_set_gate(int number, uint32_t handler)
{
    idt[number].offset_low = handler & 0xFFFF;
    idt[number].selector = 0x08;
    idt[number].zero = 0;
    idt[number].type_attr = 0x8E;
    idt[number].offset_high = (handler >> 16) & 0xFFFF;
}

void idt_init(void)
{
    for (int i = 0; i < IDT_ENTRIES; i++)
    {
        idt[i].offset_low = 0;
        idt[i].selector = 0;
        idt[i].zero = 0;
        idt[i].type_attr = 0;
        idt[i].offset_high = 0;
    }

    /* IRQ1 = interrupt 33 after PIC remapping */
    idt_set_gate(33, (uint32_t)keyboard_handler);

    idt_pointer.limit = sizeof(idt) - 1;
    idt_pointer.base = (uint32_t)&idt;

    __asm__ volatile (
        "lidtl (%0)"
        :
        : "r"(&idt_pointer)
    );
}
