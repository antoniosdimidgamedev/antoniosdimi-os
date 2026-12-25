#ifndef PIT_H
#define PIT_H

#define PIT_TICKS_PER_SECOND 30

void pit_init(void);
void pit_interrupt_handler(void);
unsigned int pit_get_ticks(void);

#endif
