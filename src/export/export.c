#include "export.h"
#include "../analyzer/analyzer.h"
#include <stdio.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <string.h>
#include <errno.h>

int ensure_dir(const char *path) {
    struct stat st;
    if (stat(path, &st) == 0) {
        if (S_ISDIR(st.st_mode)) return 0;
        fprintf(stderr, "%s exists but is not a directory\n", path);
        return -1;
    }
    if (mkdir(path, 0755) == -1) {
        if (errno == EEXIST) return 0;
        perror("mkdir");
        return -1;
    }
    return 0;
}

static void write_algo_txt(FILE *fp, const AllocationResult *r,
                           const MemoryBlock *blocks, int block_count,
                           const Process *procs, int proc_count) {
    fprintf(fp, "Algorithm: %s\n", r->algorithm_name);
    fprintf(fp, "PID: %ld\n", (long)r->pid);
    fprintf(fp, "Execution Time (ms): %.4f\n\n", r->execution_time_ms);

    fprintf(fp, "Input Blocks:\n");
    for (int i = 0; i < block_count; i++)
        fprintf(fp, "  %s = %d KB\n", blocks[i].name, blocks[i].original_size);
    fprintf(fp, "\nInput Processes:\n");
    for (int i = 0; i < proc_count; i++)
        fprintf(fp, "  %s = %d KB\n", procs[i].name, procs[i].size);

    fprintf(fp, "\nAllocation:\n");
    fprintf(fp, "%-10s %-10s %-12s %-16s\n", "Process", "Need", "Status", "Block");
    for (int i = 0; i < proc_count; i++) {
        if (r->allocation_map[i] >= 0)
            fprintf(fp, "%-10s %-10d %-12s %-16s\n", procs[i].name, procs[i].size, "ALLOCATED", r->allocation_block_name[i]);
        else
            fprintf(fp, "%-10s %-10d %-12s %-16s\n", procs[i].name, procs[i].size, "FAILED", "-");
    }
    fprintf(fp, "\nSummary:\n");
    fprintf(fp, "  Allocated: %d/%d\n", r->allocated_count, proc_count);
    fprintf(fp, "  Failed: %d\n", r->failed_count);
    fprintf(fp, "  Allocated Memory: %d KB\n", r->allocated_memory);
    fprintf(fp, "  Remaining Memory: %d KB\n", r->remaining_memory);
    fprintf(fp, "  Largest Free Block: %d KB\n", r->largest_free_block);
    fprintf(fp, "  External Fragmentation Index (EFI): %.6f\n", fragmentation_index(r));
    fprintf(fp, "  Execution Time: %.4f ms\n", r->execution_time_ms);
}

int export_results(const char *out_dir,
                   const AllocationResult results[4],
                   const MemoryBlock *blocks, int block_count,
                   const Process *procs, int proc_count,
                   double total_parallel_ms, double total_sequential_ms, int ran_sequential) {
    char path[512];
    const char *names[4] = {"first_fit.txt", "next_fit.txt", "best_fit.txt", "worst_fit.txt"};

    if (ensure_dir(out_dir) != 0) return -1;

    for (int i = 0; i < 4; i++) {
        snprintf(path, sizeof(path), "%s/%s", out_dir, names[i]);
        FILE *fp = fopen(path, "w");
        if (!fp) { perror(path); return -1; }
        write_algo_txt(fp, &results[i], blocks, block_count, procs, proc_count);
        fclose(fp);
    }

    /* comparison CSV */
    snprintf(path, sizeof(path), "%s/comparison.csv", out_dir);
    FILE *fp = fopen(path, "w");
    if (!fp) { perror(path); return -1; }
    fprintf(fp, "Algorithm,PID,Allocated,Failed,AllocatedMemoryKB,RemainingMemoryKB,LargestFreeBlockKB,EFI,ExecutionTimeMs,TotalParallelWallTimeMs\n");
    for (int i = 0; i < 4; i++) {
        const AllocationResult *r = &results[i];
        fprintf(fp, "%s,%ld,%d,%d,%d,%d,%d,%.6f,%.6f,%.6f\n",
                r->algorithm_name, (long)r->pid, r->allocated_count, r->failed_count,
                r->allocated_memory, r->remaining_memory, r->largest_free_block,
                fragmentation_index(r), r->execution_time_ms, total_parallel_ms);
    }
    fclose(fp);

    /* summary txt */
    snprintf(path, sizeof(path), "%s/summary.txt", out_dir);
    fp = fopen(path, "w");
    if (!fp) { perror(path); return -1; }
    fprintf(fp, "MEMORY ALLOCATION SIMULATOR - SUMMARY\n");
    fprintf(fp, "=====================================\n\n");
    fprintf(fp, "Blocks: %d, Processes: %d\n\n", block_count, proc_count);
    fprintf(fp, "%-12s %-6s %-6s %-10s %-10s %-10s %-10s %-10s\n",
            "Algorithm","PID","OK","Fail","Used(KB)","Free(KB)","Largest","EFI");
    for (int i = 0; i < 4; i++) {
        const AllocationResult *r = &results[i];
        fprintf(fp, "%-12s %-6ld %-6d %-10d %-10d %-10d %-10d %-10.6f\n",
                r->algorithm_name, (long)r->pid, r->allocated_count, r->failed_count,
                r->allocated_memory, r->remaining_memory, r->largest_free_block,
                fragmentation_index(r));
    }
    fprintf(fp, "\nTotal parallel wall time (fork->collect): %.4f ms\n", total_parallel_ms);
    if (ran_sequential) {
        fprintf(fp, "Total sequential wall time: %.4f ms\n", total_sequential_ms);
        fprintf(fp, "Note: For small inputs, fork/pipe/wait overhead may exceed algorithm time.\n");
    }
    fprintf(fp, "\nFragmentation formula: EFI = 1 - (LargestFreeBlock / TotalFreeMemory), EFI=0 when no free memory.\n");
    fclose(fp);

    printf("Exported results to '%s/' (first_fit.txt, next_fit.txt, best_fit.txt, worst_fit.txt, comparison.csv, summary.txt)\n", out_dir);
    return 0;
}
