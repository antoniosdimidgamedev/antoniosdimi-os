#include "../kernel/kernel.h"

static volatile int system_shutdown = 0;

void request_shutdown(void) {
    system_shutdown = 1;
}

int is_shutdown_requested(void) {
    return system_shutdown;
}

void perform_shutdown(void) {
    print_string("\nPerforming system shutdown...\n");
    shutdown_system();
}
