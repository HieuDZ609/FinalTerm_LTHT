#include "analyzer.h"
#include <stdio.h>
#include <string.h>

double fragmentation_index(const AllocationResult *r) {
    if (r->remaining_memory <= 0) return 0.0;
    return 1.0 - ((double)r->largest_free_block / (double)r->remaining_memory);
}

void print_result_detail(const AllocationResult *r, const Process *procs) {
    printf("\n--------------------------------------------\n");
    printf("Algorithm : %s\n", r->algorithm_name);
    printf("PID       : %ld\n", (long)r->pid);
    printf("--------------------------------------------\n");
    printf("%-10s %-10s %-12s %-16s\n", "Process", "Need(KB)", "Status", "Block");
    for (int i = 0; i < r->process_count; i++) {
        if (r->allocation_map[i] >= 0) {
            printf("%-10s %-10d %-12s %-16s\n",
                   procs[i].name, procs[i].size, "ALLOCATED",
                   r->allocation_block_name[i]);
        } else {
            printf("%-10s %-10d %-12s %-16s\n",
                   procs[i].name, procs[i].size, "FAILED", "-");
        }
    }
    printf("Allocated: %d/%d | Failed: %d | Used: %d KB | Free: %d KB | LargestFree: %d KB\n",
           r->allocated_count, r->process_count, r->failed_count,
           r->allocated_memory, r->remaining_memory, r->largest_free_block);
    printf("External Fragmentation Index: %.4f\n", fragmentation_index(r));
    printf("Algorithm Exec Time: %.4f ms\n", r->execution_time_ms);
}

void print_comparison_table(const AllocationResult results[4], const Process *procs, int proc_count) {
    printf("\n============================================================\n");
    printf("                 ALGORITHM COMPARISON TABLE\n");
    printf("============================================================\n");
    printf("%-12s %-6s %-6s %-10s %-10s %-10s %-8s %-10s\n",
           "Algorithm", "PID", "OK", "Fail", "Used(KB)", "Free(KB)", "EFI", "Time(ms)");
    printf("-------------------------------------------------------------------------------\n");
    for (int i = 0; i < 4; i++) {
        const AllocationResult *r = &results[i];
        printf("%-12s %-6ld %-6d %-10d %-10d %-10d %-8.4f %-10.4f\n",
               r->algorithm_name,
               (long)r->pid,
               r->allocated_count,
               r->failed_count,
               r->allocated_memory,
               r->remaining_memory,
               fragmentation_index(r),
               r->execution_time_ms);
    }
    printf("-------------------------------------------------------------------------------\n");
    printf("Total parallel wall time (parent, fork->collect): %.4f ms\n", results[0].total_parallel_time_ms);

    printf("\nAllocation map (Process -> Block):\n");
    printf("%-10s %-14s %-14s %-14s %-14s\n", "Process", "First Fit", "Next Fit", "Best Fit", "Worst Fit");
    for (int p = 0; p < proc_count; p++) {
        printf("%-10s", procs[p].name);
        for (int a = 0; a < 4; a++) {
            if (results[a].allocation_map[p] >= 0)
                printf(" %-14s", results[a].allocation_block_name[p]);
            else
                printf(" %-14s", "FAILED");
        }
        printf("\n");
    }
}
