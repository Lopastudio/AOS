// kernel_with_got.c - Kernel that uses global variables freely
#include <stdint.h>
#include "vga.h"

#define PIC1 0x20
#define PIC2 0xA0
#define PIC1_COMMAND PIC1
#define PIC1_DATA (PIC1 + 1)
#define PIC2_COMMAND PIC2
#define PIC2_DATA (PIC2 + 1)
#define ICW1_INIT 0x11
#define ICW4_8086 0x01

inline uint8_t inb(uint16_t port)
{
    uint8_t ret;
    __asm__ __volatile__("inb %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}

inline void outb(uint16_t port, uint8_t val)
{
    __asm__ __volatile__("outb %0, %1" : : "a"(val), "Nd"(port));
}

void pic_remap()
{
    uint8_t a1 = inb(PIC1_DATA);
    uint8_t a2 = inb(PIC2_DATA);

    outb(PIC1_COMMAND, ICW1_INIT);
    outb(PIC2_COMMAND, ICW1_INIT);
    outb(PIC1_DATA, 0x20); // IRQ0-7 vector 0x20-0x27
    outb(PIC2_DATA, 0x28); // IRQ8-15 vector 0x28-0x2F
    outb(PIC1_DATA, 4);
    outb(PIC2_DATA, 2);
    outb(PIC1_DATA, ICW4_8086);
    outb(PIC2_DATA, ICW4_8086);

    outb(PIC1_DATA, a1);
    outb(PIC2_DATA, a2);
}

// Simple US QWERTY scancode set 1 (partial)
static const char scancode_map[128] = {
    0, 27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b', // 0-13
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',  // 14-27
    0,                                                                       // Ctrl
    'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0, '\\',    // 28-42
    'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0, '*', 0, ' ',        // 43-57
    0                                                                        // F1-F12 skipped
};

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

struct IDTEntry idt[256];
struct IDTPointer idt_ptr;

extern void keyboard_isr_stub(); // assembly wrapper

void idt_set_gate(int n, uint32_t handler)
{
    idt[n].offset_low = handler & 0xFFFF;
    idt[n].selector = 0x08; // code segment
    idt[n].zero = 0;
    idt[n].type_attr = 0x8E; // interrupt gate
    idt[n].offset_high = (handler >> 16) & 0xFFFF;
}

void idt_init()
{
    idt_ptr.limit = sizeof(idt) - 1;
    idt_ptr.base = (uint32_t)&idt;

    for (int i = 0; i < 256; i++)
        idt_set_gate(i, 0); // set dummy handlers

    idt_set_gate(0x21, (uint32_t)keyboard_isr_stub); // IRQ1 → 0x21

    asm volatile("lidtl (%0)" : : "r"(&idt_ptr));
}
extern void keyboard_isr_stub(void);

void keyboard_handler()
{
    uint8_t scancode = inb(0x60);
    if (!(scancode & 0x80))
    {
        print("You pressed: ");
        putchar(scancode_map[scancode]);
        print("\n");
    }
    else
    {
        print("You relesed: ");
        putchar(scancode_map[scancode]);
        print("\n");
    }
}

#define KBD_DATA 0x60
#define KBD_STATUS 0x64

// Global memory pool
static uint8_t memory_pool[64 * 1024]; // 64KB
static uint32_t memory_offset = 0;

// Global string constants
static const char *welcome_msg = "Welcome to !";
static const char *system_info = "This kernel uses global variables freely";
static const char *boot_msg = "Successfully booted with GOT support";

char keyboard_read_char(void)
{
    uint8_t scancode = 0;
    while (1)
    {
        scancode = inb(KBD_DATA);
        if (scancode < 128)
        {
            return scancode_map[scancode];
        }
    }
}

void read_line(char *buffer, int max_len)
{
    uint8_t i = 0;
    while (i < max_len - 1)
    {
        char c = keyboard_read_char();
        if (c == '\r')
            break; // Enter key
        if (c == '\b')
        { // Backspace
            if (i > 0)
            {
                i--;
                putchar('\b');
                putchar(' ');
                putchar('\b');
            }
        }
        else
        {
            buffer[i++] = c;
            putchar(c);
        }
    }
    buffer[i] = 0;
    print("\n");
}


void *malloc(uint32_t size)
{
    if (memory_offset + size >= sizeof(memory_pool))
    {
        return 0;
    }
    void *ptr = &memory_pool[memory_offset];
    memory_offset += size;
    return ptr;
}

uint32_t get_memory_used(void)
{
    return memory_offset;
}

void kernel_main(void)
{
    pic_remap();
    idt_init();
    outb(0x21, inb(0x21) & ~0x02); // enable IRQ1
    asm volatile("sti");

    // Draw VGA test pattern
    draw_vga_test_pattern();

    // Optional delay to see the pattern before clearing screen
    for (volatile int i = 0; i < 1000000; i++)
        ;

    // Clear screen and set default colors for text
    set_color(VGA_WHITE, VGA_BLACK);
    clear_screen();

    // Print welcome messages using global strings
    print(welcome_msg);
    print("\n");
    print(system_info);
    print("\n");
    print(boot_msg);
    print("\n\n");

    char input_buffer[128];

    print("Type something: ");
    // read_line(input_buffer, sizeof(input_buffer));

    // print("You typed: ");
    // print(input_buffer);
    // print("\n");

    // Infinite loop
    while (1)
    {
        __asm__ __volatile__("hlt");
    }
}