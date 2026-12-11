#ifndef ALLOCATION_H
#define ALLOCATION_H

#define _POSIX_C_SOURCE 200809L

#include <stddef.h>
#include <sys/types.h>

#define MAX_BLOCKS 100
#define MAX_PROCESSES 100
#define NAME_LEN 32

typedef struct {
    char name[NAME_LEN];
    int size; /* KB */
} Process;

typedef struct {
    char name[NAME_LEN];
    int original_size; /* KB, original block size; 0 for remainder */
    int current_size;  /* KB: if free -> free size, if used -> occupied size */
    int is_free;       /* 1 = free, 0 = allocated */
    char alloc_process[NAME_LEN];
    int alloc_size;    /* KB */
} MemoryBlock;

typedef enum {
    ALGO_FIRST_FIT = 1,
    ALGO_NEXT_FIT  = 2,
    ALGO_BEST_FIT  = 3,
    ALGO_WORST_FIT = 4
} AlgorithmType;

typedef struct {
    int algorithm_id;
    char algorithm_name[32];
    pid_t pid;
    int allocated_count;
    int failed_count;
    int allocated_memory; /* KB */
    int remaining_memory; /* KB */
    int largest_free_block; /* KB */
    int total_memory; /* KB */
    double execution_time_ms;
    double total_parallel_time_ms; /* filled by parent */
    int allocation_map[MAX_PROCESSES]; /* index in working block list at allocation, or -1 */
    char allocation_block_name[MAX_PROCESSES][NAME_LEN]; /* block name for display */
    int process_count;
    int block_count; /* original block count */
} AllocationResult;

/* shared helpers (util.c) */
double now_ms(void);
const char *algo_name(int id);
void init_result(AllocationResult *r, int algo_id, int block_count, int proc_count);
void clone_blocks(MemoryBlock *dst, const MemoryBlock *src, int n);
int split_allocate(MemoryBlock *work, int *wn, int idx, const Process *p);
void finalize_result(AllocationResult *r, MemoryBlock *work, int wn);

/* algorithms */
AllocationResult run_first_fit(const MemoryBlock *blocks, int block_count,
                               const Process *procs, int proc_count);
AllocationResult run_next_fit(const MemoryBlock *blocks, int block_count,
                              const Process *procs, int proc_count);
AllocationResult run_best_fit(const MemoryBlock *blocks, int block_count,
                              const Process *procs, int proc_count);
AllocationResult run_worst_fit(const MemoryBlock *blocks, int block_count,
                               const Process *procs, int proc_count);

#endif
