# Architecture

## Overview
The simulator uses a **parent-child process model**:

- **Parent process (`main`)**: reads input, manages menu, forks children, collects results, compares/exports.
- **4 child processes**: one per algorithm (First Fit, Next Fit, Best Fit, Worst Fit).
- **IPC**: one anonymous `pipe()` per child (child writes `AllocationResult` struct, parent reads).

## Flow
1. `main` loads/reads `SimInput` (blocks + processes).
2. On parallel run, `process_manager.run_parallel()`:
   - creates 4 pipes
   - `fork()`s 4 children
   - each child closes unused fds, runs its algorithm, `write()`s result struct, `_exit(0)`
   - parent closes write ends, `read()`s 4 results, then `waitpid()`s all children
3. `analyzer` prints per-algorithm details + comparison table.
4. `export` writes per-algorithm TXT + `comparison.csv` + `summary.txt`.

## Why 4 processes?
Each algorithm is independent on the same input. This makes fork/pipe/waitpid concrete and easy to demonstrate.

## IPC details
- Data type: fixed-size `AllocationResult` struct (includes PID, counters, timing, allocation map).
- `write_full()` / `read_full()` handle partial I/O and `EINTR`.
- Parent closes unused pipe ends to avoid leaks and deadlock.
- Parent reads results before/around wait; struct is small so pipe capacity is not an issue.

## Signal handling
- `sigaction(SIGINT)` sets `volatile sig_atomic_t g_stop_requested = 1` only (async-signal-safe).
- `SIGPIPE` is ignored so write errors are reported normally.
- Parent can request children to stop (`SIGTERM`) and then `waitpid()` them.

## Measurement
- `clock_gettime(CLOCK_MONOTONIC)` for per-algorithm execution time (ms).
- Parent measures total wall time from before fork loop to after all children collected (includes OS overhead).

## Memory allocation model
- Variable partitions with **splitting**.
- On allocation: block split into allocated part (exact process size) + remaining free hole.
- No coalescing (keeps external fragmentation visible).
- EFI = `1 - LargestFreeBlock / TotalFreeMemory` (0 when TotalFreeMemory == 0).
