#ifndef EXPORT_H
#define EXPORT_H

#include "../algorithms/allocation.h"

int ensure_dir(const char *path);
int export_results(const char *out_dir,
                   const AllocationResult results[4],
                   const MemoryBlock *blocks, int block_count,
                   const Process *procs, int proc_count,
                   double total_parallel_ms, double total_sequential_ms, int ran_sequential);

#endif
