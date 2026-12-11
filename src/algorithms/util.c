#include "allocation.h"
#include <string.h>
#include <unistd.h>
#include <time.h>
#include <stdio.h>

double now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec * 1000.0 + (double)ts.tv_nsec / 1000000.0;
}

const char *algo_name(int id) {
    switch (id) {
        case ALGO_FIRST_FIT: return "First Fit";
        case ALGO_NEXT_FIT:  return "Next Fit";
        case ALGO_BEST_FIT:  return "Best Fit";
        case ALGO_WORST_FIT: return "Worst Fit";
        default: return "Unknown";
    }
}

void init_result(AllocationResult *r, int algo_id, int block_count, int proc_count) {
    memset(r, 0, sizeof(*r));
    r->algorithm_id = algo_id;
    snprintf(r->algorithm_name, sizeof(r->algorithm_name), "%s", algo_name(algo_id));
    r->pid = getpid();
    r->block_count = block_count;
    r->process_count = proc_count;
    r->total_parallel_time_ms = 0.0;
    for (int i = 0; i < MAX_PROCESSES; i++) r->allocation_map[i] = -1;
}

void clone_blocks(MemoryBlock *dst, const MemoryBlock *src, int n) {
    for (int i = 0; i < n; i++) dst[i] = src[i];
}

int split_allocate(MemoryBlock *work, int *wn, int idx, const Process *p) {
    int leftover = work[idx].current_size - p->size;
    char base[NAME_LEN];
    snprintf(base, NAME_LEN, "%s", work[idx].name);

    work[idx].is_free = 0;
    work[idx].alloc_size = p->size;
    snprintf(work[idx].alloc_process, NAME_LEN, "%s", p->name);
    work[idx].current_size = p->size;

    if (leftover > 0 && *wn < MAX_BLOCKS * 4) {
        int k;
        for (k = *wn; k > idx + 1; k--) work[k] = work[k - 1];
        snprintf(work[idx + 1].name, NAME_LEN, "%.26s-r", base);
        work[idx + 1].original_size = 0;
        work[idx + 1].current_size = leftover;
        work[idx + 1].is_free = 1;
        work[idx + 1].alloc_process[0] = '\0';
        work[idx + 1].alloc_size = 0;
        (*wn)++;
        return 1; /* remainder created at idx+1 */
    }
    return 0;
}

void finalize_result(AllocationResult *r, MemoryBlock *work, int wn) {
    r->remaining_memory = 0;
    r->largest_free_block = 0;
    r->total_memory = 0;
    r->allocated_memory = 0;
    r->allocated_count = 0;
    r->failed_count = 0;
    /* total memory should be based on original blocks; but we track via original_size>0 plus
       allocated blocks that came from originals. Easier: sum current_size for free + alloc_size for used
       gives total current; but original total is stable. We'll compute total as sum of all slots' effective sizes. */
    for (int i = 0; i < wn; i++) {
        r->total_memory += work[i].current_size;
        if (work[i].is_free) {
            r->remaining_memory += work[i].current_size;
            if (work[i].current_size > r->largest_free_block)
                r->largest_free_block = work[i].current_size;
        } else {
            r->allocated_memory += work[i].alloc_size;
        }
    }
    for (int i = 0; i < r->process_count; i++) {
        if (r->allocation_map[i] >= 0) r->allocated_count++;
        else r->failed_count++;
    }
}
