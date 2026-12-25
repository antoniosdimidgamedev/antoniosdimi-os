#include "../kernel/kernel.h"

typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;

#define SCANCODE_QUEUE_SIZE 64

static volatile unsigned char scancode_queue[SCANCODE_QUEUE_SIZE];
static volatile unsigned char queue_head;
static volatile unsigned char queue_tail;

static unsigned char inb(unsigned short port) {
    unsigned char value;
    __asm__ volatile("inb %1, %0" : "=a"(value) : "d"(port));
    return value;
}

static void queue_scancode(unsigned char scancode) {
    unsigned char next = (unsigned char)((queue_head + 1) & (SCANCODE_QUEUE_SIZE - 1));
    if (next != queue_tail) {
        scancode_queue[queue_head] = scancode;
        queue_head = next;
    }
}

unsigned char keyboard_pop_scancode(void) {
    unsigned char tail = queue_tail;
    if (tail == queue_head) return 0;
    unsigned char scancode = scancode_queue[tail];
    queue_tail = (unsigned char)((tail + 1) & (SCANCODE_QUEUE_SIZE - 1));
    return scancode;
}

void keyboard_interrupt_handler(void) {
    while (inb(0x64) & 0x01) {
        unsigned char scancode = inb(0x60);
        if (scancode != 0) queue_scancode(scancode);
    }
}

struct idt_entry {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t zero;
    uint8_t type_attr;
    uint16_t offset_high;
} __attribute__((packed));

struct idt_pointer {
    uint16_t limit;
    uint32_t base;
} __attribute__((packed));

extern void asm_keyboard_handler(void);
extern void asm_timer_handler(void);

static void outb(unsigned short port, unsigned char value) {
    __asm__ volatile("outb %0, %1" : : "a"(value), "d"(port));
}

void keyboard_init(void) {
    static struct idt_entry idt[256];
    struct idt_pointer idtp;
    uint32_t handler = (uint32_t)asm_keyboard_handler;
    uint32_t timer_handler = (uint32_t)asm_timer_handler;

    idt[32].offset_low = (uint16_t)timer_handler;
    idt[32].selector = 0x08;
    idt[32].zero = 0;
    idt[32].type_attr = 0x8E;
    idt[32].offset_high = (uint16_t)(timer_handler >> 16);
    idt[33].offset_low = (uint16_t)handler;
    idt[33].selector = 0x08;
    idt[33].zero = 0;
    idt[33].type_attr = 0x8E;
    idt[33].offset_high = (uint16_t)(handler >> 16);

    idtp.limit = (uint16_t)(sizeof(idt) - 1);
    idtp.base = (uint32_t)&idt[0];
    __asm__ volatile("lidt %0" : : "m"(idtp));

    __asm__ volatile("cli");
    outb(0x20, 0x11);
    outb(0xa0, 0x11);
    outb(0x21, 0x20);
    outb(0xa1, 0x28);
    outb(0x21, 0x04);
    outb(0xa1, 0x02);
    outb(0x21, 0x01);
    outb(0xa1, 0x01);
    outb(0x21, 0xfc);
    outb(0xa1, 0xff);
    __asm__ volatile("sti");
}
