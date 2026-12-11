#ifndef ANALYZER_H
#define ANALYZER_H

#include "../algorithms/allocation.h"

void print_result_detail(const AllocationResult *r, const Process *procs);
void print_comparison_table(const AllocationResult results[4], const Process *procs, int proc_count);
double fragmentation_index(const AllocationResult *r);

#endif
