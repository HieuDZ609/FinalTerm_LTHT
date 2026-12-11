#include "ipc.h"
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <stdio.h>

int create_pipes(int pipes_fd[4][2]) {
    for (int i = 0; i < 4; i++) {
        if (pipe(pipes_fd[i]) == -1) {
            perror("pipe");
            /* close already created */
            for (int j = 0; j < i; j++) {
                close(pipes_fd[j][0]);
                close(pipes_fd[j][1]);
            }
            return -1;
        }
    }
    return 0;
}

void close_unused_pipes(int pipes_fd[4][2], int child_index, int is_child) {
    for (int i = 0; i < 4; i++) {
        if (is_child) {
            if (i == child_index) {
                /* child keeps write end */
                close(pipes_fd[i][0]);
            } else {
                close(pipes_fd[i][0]);
                close(pipes_fd[i][1]);
            }
        } else {
            /* parent keeps read ends only */
            close(pipes_fd[i][1]);
        }
    }
}

void close_all_pipes(int pipes_fd[4][2]) {
    for (int i = 0; i < 4; i++) {
        close(pipes_fd[i][0]);
        close(pipes_fd[i][1]);
    }
}

static ssize_t write_full(int fd, const void *buf, size_t count) {
    const char *p = (const char *)buf;
    size_t left = count;
    while (left > 0) {
        ssize_t n = write(fd, p, left);
        if (n < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (n == 0) break;
        p += n;
        left -= (size_t)n;
    }
    return (ssize_t)(count - left);
}

static ssize_t read_full(int fd, void *buf, size_t count) {
    char *p = (char *)buf;
    size_t left = count;
    while (left > 0) {
        ssize_t n = read(fd, p, left);
        if (n < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        if (n == 0) break; /* EOF */
        p += n;
        left -= (size_t)n;
    }
    return (ssize_t)(count - left);
}

int send_result(int write_fd, const AllocationResult *res) {
    ssize_t n = write_full(write_fd, res, sizeof(*res));
    if (n != (ssize_t)sizeof(*res)) {
        perror("write result");
        return -1;
    }
    return 0;
}

int recv_result(int read_fd, AllocationResult *res) {
    ssize_t n = read_full(read_fd, res, sizeof(*res));
    if (n != (ssize_t)sizeof(*res)) {
        if (n < 0) perror("read result");
        else fprintf(stderr, "read result: short read (%zd/%zu)\n", n, sizeof(*res));
        return -1;
    }
    return 0;
}
