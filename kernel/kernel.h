#ifndef KERNEL_H
#define KERNEL_H

void kernel_main(void);
void clear_screen(void);
void put_char(char c);
void print_string(const char *str);
void shutdown_system(void);
void reboot_system(void);

#endif
