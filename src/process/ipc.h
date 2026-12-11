#ifndef IPC_H
#define IPC_H

#include "../algorithms/allocation.h"

int create_pipes(int pipes_fd[4][2]);
void close_unused_pipes(int pipes_fd[4][2], int child_index, int is_child);
int send_result(int write_fd, const AllocationResult *res);
int recv_result(int read_fd, AllocationResult *res);
void close_all_pipes(int pipes_fd[4][2]);

#endif
