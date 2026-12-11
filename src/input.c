#include "input.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <limits.h>

int get_env_int(const char *name, int fallback) {
    const char *v = getenv(name);
    char *end = NULL;
    long n;
    if (!v || v[0] == '\0') return fallback;
    errno = 0;
    n = strtol(v, &end, 10);
    if (errno != 0 || end == v || *end != '\0' || n <= 0 || n > INT_MAX) {
        fprintf(stderr, "[WARN] Invalid %s='%s', using default %d\n", name, v, fallback);
        return fallback;
    }
    return (int)n;
}

int validate_size(int value) {
    return value > 0;
}

static void clear_stdin(void) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
}

int input_blocks(MemoryBlock *blocks, int *count, int max_blocks) {
    int n;
    printf("\nNumber of memory blocks (1-%d): ", max_blocks);
    if (scanf("%d", &n) != 1) {
        clear_stdin();
        fprintf(stderr, "Invalid input.\n");
        return -1;
    }
    if (n <= 0 || n > max_blocks) {
        fprintf(stderr, "Block count out of range.\n");
        return -1;
    }
    for (int i = 0; i < n; i++) {
        int sz;
        snprintf(blocks[i].name, NAME_LEN, "B%d", i + 1);
        printf("  %s size (KB): ", blocks[i].name);
        if (scanf("%d", &sz) != 1) {
            clear_stdin();
            fprintf(stderr, "Invalid size input.\n");
            return -1;
        }
        if (!validate_size(sz)) {
            fprintf(stderr, "Size must be > 0.\n");
            return -1;
        }
        blocks[i].original_size = sz;
        blocks[i].current_size = sz;
        blocks[i].is_free = 1;
        blocks[i].alloc_process[0] = '\0';
        blocks[i].alloc_size = 0;
    }
    *count = n;
    printf("Loaded %d memory blocks.\n", n);
    return 0;
}

int input_processes(Process *procs, int *count, int max_procs) {
    int n;
    printf("\nNumber of processes (1-%d): ", max_procs);
    if (scanf("%d", &n) != 1) {
        clear_stdin();
        fprintf(stderr, "Invalid input.\n");
        return -1;
    }
    if (n <= 0 || n > max_procs) {
        fprintf(stderr, "Process count out of range.\n");
        return -1;
    }
    for (int i = 0; i < n; i++) {
        int sz;
        snprintf(procs[i].name, NAME_LEN, "P%d", i + 1);
        printf("  %s size (KB): ", procs[i].name);
        if (scanf("%d", &sz) != 1) {
            clear_stdin();
            fprintf(stderr, "Invalid size input.\n");
            return -1;
        }
        if (!validate_size(sz)) {
            fprintf(stderr, "Size must be > 0.\n");
            return -1;
        }
        procs[i].size = sz;
    }
    *count = n;
    printf("Loaded %d processes.\n", n);
    return 0;
}

void load_default_input(MemoryBlock *blocks, int *block_count, Process *procs, int *proc_count) {
    int b[] = {100, 500, 200, 300, 600};
    int p[] = {212, 417, 112, 426};
    *block_count = 5;
    *proc_count = 4;
    for (int i = 0; i < *block_count; i++) {
        snprintf(blocks[i].name, NAME_LEN, "B%d", i + 1);
        blocks[i].original_size = b[i];
        blocks[i].current_size = b[i];
        blocks[i].is_free = 1;
        blocks[i].alloc_process[0] = '\0';
        blocks[i].alloc_size = 0;
    }
    for (int i = 0; i < *proc_count; i++) {
        snprintf(procs[i].name, NAME_LEN, "P%d", i + 1);
        procs[i].size = p[i];
    }
    printf("Loaded default dataset (5 blocks, 4 processes).\n");
}

void print_input(const MemoryBlock *blocks, int block_count, const Process *procs, int proc_count) {
    printf("\n====================================\n");
    printf("       MEMORY ALLOCATION INPUT\n");
    printf("====================================\n");
    printf("Memory Blocks (%d):\n", block_count);
    for (int i = 0; i < block_count; i++) {
        printf("  %s = %d KB\n", blocks[i].name, blocks[i].original_size);
    }
    printf("\nProcesses (%d):\n", proc_count);
    for (int i = 0; i < proc_count; i++) {
        printf("  %s = %d KB\n", procs[i].name, procs[i].size);
    }
}
