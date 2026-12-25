#include "pit.h"

static volatile unsigned int timer_ticks;

static void outb(unsigned short port, unsigned char value) {
    __asm__ volatile("outb %0, %1" : : "a"(value), "d"(port));
}

void pit_init(void) {
    unsigned int divisor = 1193182 / PIT_TICKS_PER_SECOND;
    outb(0x43, 0x36);
    outb(0x40, (unsigned char)(divisor & 0xff));
    outb(0x40, (unsigned char)(divisor >> 8));
}

void pit_interrupt_handler(void) {
    timer_ticks++;
}

unsigned int pit_get_ticks(void) {
    return timer_ticks;
}
