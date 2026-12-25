#ifndef KEYBOARD_H
#define KEYBOARD_H

void keyboard_init(void);
void keyboard_interrupt_handler(void);
unsigned char keyboard_pop_scancode(void);

#endif
