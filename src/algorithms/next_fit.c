#include "allocation.h"
#include <string.h>
#include <stdio.h>

AllocationResult run_next_fit(const MemoryBlock *blocks, int block_count,
                              const Process *procs, int proc_count) {
    AllocationResult r;
    MemoryBlock work[MAX_BLOCKS * 4];
    int wn = block_count;
    int last = 0;
    double t0 = now_ms();

    init_result(&r, ALGO_NEXT_FIT, block_count, proc_count);
    clone_blocks(work, blocks, block_count);

    for (int i = 0; i < proc_count; i++) {
        int count = 0;
        int j;
        int allocated = 0;
        r.allocation_map[i] = -1;
        r.allocation_block_name[i][0] = '\0';
        if (wn <= 0) continue;
        j = last % wn;
        while (count < wn) {
            if (work[j].is_free && work[j].current_size >= procs[i].size) {
                char bname[NAME_LEN];
                snprintf(bname, NAME_LEN, "%s", work[j].name);
                r.allocation_map[i] = j;
                snprintf(r.allocation_block_name[i], NAME_LEN, "%s", bname);
                split_allocate(work, &wn, j, &procs[i]);
                /* next search starts after this allocated slot (and after remainder if inserted) */
                last = j + 1;
                if (last >= wn) last = 0;
                allocated = 1;
                break;
            }
            j = (j + 1) % wn;
            count++;
        }
        (void)allocated;
    }

    r.execution_time_ms = now_ms() - t0;
    finalize_result(&r, work, wn);
    r.block_count = block_count;
    return r;
}
