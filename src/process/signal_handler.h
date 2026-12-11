#ifndef SIGNAL_HANDLER_H
#define SIGNAL_HANDLER_H

#include <signal.h>

extern volatile sig_atomic_t g_stop_requested;

int setup_signal_handlers(void);
void request_children_stop(pid_t children[4], int count);
const char *stop_reason(void);

#endif
