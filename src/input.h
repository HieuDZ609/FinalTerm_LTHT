#ifndef INPUT_H
#define INPUT_H

#include "algorithms/allocation.h"

int input_blocks(MemoryBlock *blocks, int *count, int max_blocks);
int input_processes(Process *procs, int *count, int max_procs);
void load_default_input(MemoryBlock *blocks, int *block_count, Process *procs, int *proc_count);
void print_input(const MemoryBlock *blocks, int block_count, const Process *procs, int proc_count);
int validate_size(int value);
int get_env_int(const char *name, int fallback);

#endif
