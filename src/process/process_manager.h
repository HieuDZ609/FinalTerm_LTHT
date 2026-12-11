#ifndef PROCESS_MANAGER_H
#define PROCESS_MANAGER_H

#include "../algorithms/allocation.h"

typedef struct {
    MemoryBlock blocks[MAX_BLOCKS];
    int block_count;
    Process procs[MAX_PROCESSES];
    int proc_count;
    int max_blocks;
    int max_procs;
} SimInput;

int run_parallel(const SimInput *in, AllocationResult results[4], double *total_parallel_ms);
int run_sequential(const SimInput *in, AllocationResult results[4], double *total_seq_ms);

#endif
