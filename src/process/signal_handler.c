#define _POSIX_C_SOURCE 200809L
#include "signal_handler.h"
#include <string.h>
#include <unistd.h>
#include <stdio.h>

volatile sig_atomic_t g_stop_requested = 0;

static void handle_sigint(int signo) {
    (void)signo;
    g_stop_requested = 1;
    /* async-signal-safe: just set flag */
}

int setup_signal_handlers(void) {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = handle_sigint;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0; /* no SA_RESTART so blocking calls can be interrupted */
    if (sigaction(SIGINT, &sa, NULL) == -1) {
        perror("sigaction SIGINT");
        return -1;
    }
    /* ignore SIGPIPE so we get write() error instead of process death */
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = SIG_IGN;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = 0;
    if (sigaction(SIGPIPE, &sa, NULL) == -1) {
        perror("sigaction SIGPIPE");
        return -1;
    }
    return 0;
}

void request_children_stop(pid_t children[4], int count) {
    for (int i = 0; i < count; i++) {
        if (children[i] > 0) {
            kill(children[i], SIGTERM);
        }
    }
}

const char *stop_reason(void) {
    return g_stop_requested ? "SIGINT (Ctrl+C)" : "normal";
}
