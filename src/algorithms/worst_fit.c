#include "allocation.h"
#include <string.h>
#include <stdio.h>

AllocationResult run_worst_fit(const MemoryBlock *blocks, int block_count,
                               const Process *procs, int proc_count) {
    AllocationResult r;
    MemoryBlock work[MAX_BLOCKS * 4];
    int wn = block_count;
    double t0 = now_ms();

    init_result(&r, ALGO_WORST_FIT, block_count, proc_count);
    clone_blocks(work, blocks, block_count);

    for (int i = 0; i < proc_count; i++) {
        int worst = -1;
        r.allocation_map[i] = -1;
        r.allocation_block_name[i][0] = '\0';
        for (int j = 0; j < wn; j++) {
            if (work[j].is_free && work[j].current_size >= procs[i].size) {
                if (worst == -1 || work[j].current_size > work[worst].current_size) {
                    worst = j;
                }
            }
        }
        if (worst != -1) {
            char bname[NAME_LEN];
            snprintf(bname, NAME_LEN, "%s", work[worst].name);
            r.allocation_map[i] = worst;
            snprintf(r.allocation_block_name[i], NAME_LEN, "%s", bname);
            split_allocate(work, &wn, worst, &procs[i]);
        }
    }

    r.execution_time_ms = now_ms() - t0;
    finalize_result(&r, work, wn);
    r.block_count = block_count;
    return r;
}
