#ifndef SHUTDOWN_H
#define SHUTDOWN_H

void request_shutdown(void);
int is_shutdown_requested(void);
void perform_shutdown(void);

#endif
