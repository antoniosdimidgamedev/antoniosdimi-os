#include "kernel.h"
#include "../drivers/keyboard.h"
#include "../drivers/pit.h"

#define VGA_MEMORY 0xB8000
#define VGA_WIDTH 80
#define VGA_HEIGHT 25

static int cursor_x;
static int cursor_y;
static int left_shift_pressed;
static int right_shift_pressed;
static int caps_lock_on;
static int extended_scancode;
static int pause_scancodes;
static char input_buffer[80];
static int input_length;

static unsigned char *vga(void) {
    return (unsigned char *)VGA_MEMORY;
}

static void write_cell(int x, int y, char character, unsigned char color) {
    int offset = (y * VGA_WIDTH + x) * 2;
    vga()[offset] = (unsigned char)character;
    vga()[offset + 1] = color;
}

static int string_equal(const char *a, const char *b) {
    int i = 0;
    while (a[i] && b[i]) {
        if (a[i] != b[i]) return 0;
        i++;
    }
    return a[i] == b[i];
}

static int string_starts(const char *text, const char *prefix) {
    int i = 0;
    while (prefix[i]) {
        if (text[i] != prefix[i]) return 0;
        i++;
    }
    return 1;
}

void clear_screen(void) {
    unsigned char *screen = vga();
    for (int i = 0; i < VGA_WIDTH * VGA_HEIGHT * 2; i += 2) {
        screen[i] = ' ';
        screen[i + 1] = 0x07;
    }
    cursor_x = 0;
    cursor_y = 0;
}

static void scroll_if_needed(void) {
    unsigned char *screen = vga();
    if (cursor_y < VGA_HEIGHT) return;
    for (int y = 0; y < VGA_HEIGHT - 1; y++) {
        for (int x = 0; x < VGA_WIDTH; x++) {
            int dst = (y * VGA_WIDTH + x) * 2;
            int src = ((y + 1) * VGA_WIDTH + x) * 2;
            screen[dst] = screen[src];
            screen[dst + 1] = screen[src + 1];
        }
    }
    for (int x = 0; x < VGA_WIDTH; x++) {
        int dst = ((VGA_HEIGHT - 1) * VGA_WIDTH + x) * 2;
        screen[dst] = ' ';
        screen[dst + 1] = 0x07;
    }
    cursor_y = VGA_HEIGHT - 1;
}

void put_char(char c) {
    unsigned char *screen = vga();
    if (c == '\n') {
        cursor_x = 0;
        cursor_y++;
        scroll_if_needed();
        return;
    }
    if (c == '\r') {
        cursor_x = 0;
        return;
    }
    int offset = (cursor_y * VGA_WIDTH + cursor_x) * 2;
    screen[offset] = (unsigned char)c;
    screen[offset + 1] = 0x07;
    cursor_x++;
    if (cursor_x >= VGA_WIDTH) {
        cursor_x = 0;
        cursor_y++;
        scroll_if_needed();
    }
}

void print_string(const char *str) {
    for (int i = 0; str[i]; i++) put_char(str[i]);
}

static void print_int(unsigned int value) {
    char digits[11];
    int i = 0;
    if (value == 0) {
        put_char('0');
        return;
    }
    while (value) {
        digits[i++] = (char)('0' + value % 10);
        value /= 10;
    }
    while (i) put_char(digits[--i]);
}

void reboot_system(void) {
    __asm__ volatile("cli");
    __asm__ volatile("outb %0, %1" : : "a"((unsigned char)0xfe), "d"((unsigned short)0x64));
    for (;;) __asm__ volatile("hlt");
}

void shutdown_system(void) {
    print_string("\nShutting down...\n");
    __asm__ volatile(
        "movw $0x2000, %%ax\n"
        "movw $0x604, %%dx\n"
        "outw %%ax, %%dx\n"
        "cli\n"
        ".shutdown_halt:\n"
        "hlt\n"
        "jmp .shutdown_halt\n"
        :
        :
        : "ax", "dx", "memory"
    );
}

static void print_prompt(void) {
    print_string("root@antoniosdimi-os:");
    print_string("/ $ ");
}

static void erase_last_char(void) {
    if (input_length == 0) return;
    input_length--;
    input_buffer[input_length] = 0;
    if (cursor_x == 0 && cursor_y > 0) {
        cursor_x = VGA_WIDTH - 1;
        cursor_y--;
    } else if (cursor_x > 0) {
        cursor_x--;
    }
    int offset = (cursor_y * VGA_WIDTH + cursor_x) * 2;
    vga()[offset] = ' ';
    vga()[offset + 1] = 0x07;
}

static void execute_command(char *command);

static char scancode_to_ascii(unsigned char scan, int shift) {
    static const char number_row[] = "1234567890-=";
    static const char shifted_number_row[] = "!@#$%^&*()_+";
    static const char top_row[] = "qwertyuiop";
    static const char home_row[] = "asdfghjkl";
    static const char bottom_row[] = "zxcvbnm";
    if (scan >= 0x02 && scan <= 0x0d)
        return shift ? shifted_number_row[scan - 0x02] : number_row[scan - 0x02];
    if (scan >= 0x10 && scan <= 0x19) return top_row[scan - 0x10];
    if (scan >= 0x1e && scan <= 0x26) return home_row[scan - 0x1e];
    if (scan >= 0x2c && scan <= 0x32) return bottom_row[scan - 0x2c];
    switch (scan) {
        case 0x1a: return shift ? '{' : '[';
        case 0x1b: return shift ? '}' : ']';
        case 0x27: return shift ? ':' : ';';
        case 0x28: return shift ? '"' : '\'';
        case 0x29: return shift ? '~' : '`';
        case 0x2b: return shift ? '|' : '\\';
        case 0x33: return shift ? '<' : ',';
        case 0x34: return shift ? '>' : '.';
        case 0x35: return shift ? '?' : '/';
        case 0x39: return ' ';
        default: break;
    }
    return 0;
}

static int process_scancode(unsigned char scan, int in_gui) {
    if (pause_scancodes) {
        pause_scancodes--;
        return 0;
    }
    if (scan == 0xe1) {
        pause_scancodes = 5;
        return 0;
    }
    if (scan == 0xe0) {
        extended_scancode = 1;
        return 0;
    }
    if (extended_scancode) {
        extended_scancode = 0;
        return 0;
    }

    int released = (scan & 0x80) != 0;
    unsigned char key = scan & 0x7f;
    if (key == 0x2a) {
        left_shift_pressed = !released;
        return 0;
    }
    if (key == 0x36) {
        right_shift_pressed = !released;
        return 0;
    }
    if (released) return 0;
    if (key == 0x3a) {
        caps_lock_on = !caps_lock_on;
        return 0;
    }
    if (key == 0x01) {
        if (in_gui) {
            clear_screen();
            print_string("Antoniosdimi OS shell\n");
            return 1;
        }
        input_length = 0;
        input_buffer[0] = 0;
        print_string("\n");
        print_prompt();
        return 0;
    }
    if (key == 0x0e) {
        erase_last_char();
        return 0;
    }
    if (key == 0x1c) {
        put_char('\n');
        execute_command(input_buffer);
        input_length = 0;
        input_buffer[0] = 0;
        print_prompt();
        return 0;
    }
    if (key == 0x39 && input_length == 0) {
        shutdown_system();
    }

    int shift = left_shift_pressed || right_shift_pressed;
    char character = scancode_to_ascii(key, shift);
    if (character >= 'a' && character <= 'z' && (caps_lock_on != shift))
        character = (char)(character - 'a' + 'A');
    if (character && input_length < (int)sizeof(input_buffer) - 1) {
        input_buffer[input_length++] = character;
        input_buffer[input_length] = 0;
        put_char(character);
    }
    return 0;
}

static void draw_desktop(void) {
    unsigned char *screen = vga();
    for (int y = 0; y < VGA_HEIGHT; y++) {
        for (int x = 0; x < VGA_WIDTH; x++) {
            int offset = (y * VGA_WIDTH + x) * 2;
            screen[offset] = ' ';
            screen[offset + 1] = (y == 0) ? 0x1f : 0x20;
        }
    }
    cursor_x = 1;
    cursor_y = 0;
    print_string(" Antoniosdimi OS");
    cursor_x = 65;
    print_string("FPS 30");
    write_cell(79, 0, '|', 0x1f);
    cursor_x = 2;
    cursor_y = 2;
    print_string("[ Terminal ]");
    cursor_x = 2;
    cursor_y = 4;
    print_string("Type Linux-like commands here.");
    cursor_x = 2;
    cursor_y = 6;
    print_string("ESC exits the desktop.");
}

static void render_desktop_frame(unsigned int frame) {
    static const char animation[] = "|/-\\";
    write_cell(75, 0, (char)('0' + (frame / 10) % 3), 0x1f);
    write_cell(76, 0, (char)('0' + frame % 10), 0x1f);
    write_cell(79, 0, animation[frame % 4], 0x1f);
}

static void gui_mode(void) {
    draw_desktop();
    cursor_x = 2;
    cursor_y = 10;
    print_prompt();
    input_length = 0;
    input_buffer[0] = 0;
    unsigned int last_frame_tick = pit_get_ticks();

    for (;;) {
        unsigned char key;
        while ((key = keyboard_pop_scancode()) != 0) {
            if (process_scancode(key, 1)) return;
        }
        unsigned int ticks = pit_get_ticks();
        if (ticks != last_frame_tick) {
            last_frame_tick = ticks;
            render_desktop_frame(ticks % PIT_TICKS_PER_SECOND);
        }
        __asm__ volatile("hlt");
    }
}

static void execute_command(char *command) {
    if (command[0] == 0) return;

    if (string_equal(command, "help") || string_equal(command, "man")) {
        print_string("Commands: help clear echo uname hostname pwd ls whoami\n");
        print_string("          uptime free cat gui shutdown reboot history exit\n");
    } else if (string_equal(command, "clear")) {
        clear_screen();
    } else if (string_starts(command, "echo ")) {
        print_string(command + 5);
        put_char('\n');
    } else if (string_equal(command, "uname")) {
        print_string("Antoniosdimi OS 1.1 i686\n");
    } else if (string_equal(command, "uname -a")) {
        print_string("Antoniosdimi OS 1.1 #1 i686 VGA/PIC/PS2\n");
    } else if (string_equal(command, "hostname")) {
        print_string("antoniosdimi-os\n");
    } else if (string_equal(command, "pwd")) {
        print_string("/\n");
    } else if (string_equal(command, "ls") || string_equal(command, "ls -la")) {
        print_string("bin  dev  etc  home  proc  root  tmp  usr\n");
    } else if (string_equal(command, "whoami")) {
        print_string("root\n");
    } else if (string_equal(command, "uptime")) {
        print_string("up ");
        print_int(pit_get_ticks() / PIT_TICKS_PER_SECOND);
        print_string(" seconds\n");
    } else if (string_equal(command, "free")) {
        print_string("              total        used        free\n");
        print_string("Mem:        131072 KB     16384 KB    114688 KB\n");
    } else if (string_starts(command, "cat ")) {
        if (string_equal(command + 4, "/etc/os-release")) {
            print_string("NAME=\"Antoniosdimi OS\"\nVERSION=1.1\n");
        } else {
            print_string("cat: ");
            print_string(command + 4);
            print_string(": No such file or directory\n");
        }
    } else if (string_equal(command, "gui") || string_equal(command, "startx")) {
        gui_mode();
    } else if (string_equal(command, "shutdown") ||
               string_equal(command, "shutdown now") ||
               string_equal(command, "poweroff")) {
        shutdown_system();
    } else if (string_equal(command, "reboot")) {
        reboot_system();
    } else if (string_equal(command, "history")) {
        print_string("Shell history is not implemented yet.\n");
    } else if (string_equal(command, "exit") || string_equal(command, "logout")) {
        print_string("Use GUI or shutdown to stop Antoniosdimi OS.\n");
    } else {
        print_string(command);
        print_string(": command not found\n");
    }
}

void kernel_main(void) {
    clear_screen();
    pit_init();
    keyboard_init();
    print_string("Antoniosdimi OS 1.1\n");
    print_string("Type 'help' for commands. Type 'gui' for desktop.\n");
    print_string("Press SPACE or type 'shutdown' to power off.\n\n");
    print_prompt();
    input_length = 0;
    input_buffer[0] = 0;

    for (;;) {
        unsigned char key;
        while ((key = keyboard_pop_scancode()) != 0) {
            process_scancode(key, 0);
        }
        __asm__ volatile("hlt");
    }
}
