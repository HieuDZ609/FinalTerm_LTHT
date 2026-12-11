# Memory Allocation Algorithms Simulator (OS Project)

**Design and Implementation of a Memory Allocation Simulator Using First Fit, Next Fit, Best Fit, and Worst Fit with Process Management and IPC on Linux.**

## 1. Overview
This project simulates contiguous memory allocation (variable partition, splitting) and compares 4 algorithms:
- First Fit
- Next Fit
- Best Fit
- Worst Fit

It also demonstrates Linux OS concepts:
- `fork()` to create 4 child processes (one per algorithm)
- `pipe()` to send each child's `AllocationResult` struct to the parent
- `waitpid()` to reap children and report exit status
- `sigaction()` to handle `SIGINT` (Ctrl+C) safely
- `clock_gettime()` to measure algorithm execution time
- Environment variables (`MAX_BLOCKS`, `MAX_PROCESSES`, `OUTPUT_DIR`)

> Memory is simulated with in-program data structures (arrays). Children do **not** allocate real system RAM to represent blocks.

## 2. Project Structure
```
Memory-Allocation-Simulator/
├── src/
│   ├── main.c
│   ├── input.c / input.h
│   ├── algorithms/
│   │   ├── allocation.h
│   │   ├── util.c
│   │   ├── first_fit.c
│   │   ├── next_fit.c
│   │   ├── best_fit.c
│   │   └── worst_fit.c
│   ├── process/
│   │   ├── process_manager.c/.h   (fork + orchestration)
│   │   ├── ipc.c/.h               (pipe create/read/write)
│   │   └── signal_handler.c/.h    (sigaction SIGINT/SIGPIPE)
│   ├── analyzer/
│   │   └── analyzer.c/.h
│   └── export/
│       └── export.c/.h
├── tests/
│   ├── test_normal.txt
│   ├── test_insufficient.txt
│   └── test_fragmentation.txt
├── results/
├── docs/
│   ├── architecture.md
│   └── test_report.md
├── Makefile
└── README.md
```

## 3. Build & Run (Ubuntu)
```bash
make
./memsim
```
Or manually:
```bash
gcc -Wall -Wextra -Wpedantic -O2 -D_POSIX_C_SOURCE=200809L -o memsim \
  src/main.c src/input.c \
  src/algorithms/util.c src/algorithms/first_fit.c src/algorithms/next_fit.c src/algorithms/best_fit.c src/algorithms/worst_fit.c \
  src/process/ipc.c src/process/signal_handler.c src/process/process_manager.c \
  src/analyzer/analyzer.c src/export/export.c
./memsim
```

## 4. Menu
1. Enter memory blocks
2. Enter processes
3. Load default dataset
4. Show current input
5. Run SEQUENTIAL (baseline)
6. Run PARALLEL (4 child processes + pipe)  <-- demonstrates fork/pipe/waitpid
7. Run BOTH and compare times
8. Export last results (TXT + CSV)
0. Exit

## 5. How the parallel mode works
1. Parent reads input and creates 4 pipes (`pipe()`).
2. Parent forks 4 children (`fork()`). Each child gets a dedicated algorithm.
3. Each child runs its algorithm, measures execution time (`clock_gettime`), then `write()`s an `AllocationResult` struct to its pipe and `_exit(0)`.
4. Parent closes write ends, `read()`s results from pipes, then `waitpid()`s each child and reports exit status.
5. Parent prints comparison table and exports files.

Safety details:
- Parent closes unused pipe ends (avoids dangling writers/readers).
- `read()`/`write()` handle partial transfers and `EINTR`.
- `SIGPIPE` ignored so broken pipe returns an error instead of killing the process.
- `SIGINT` handler sets a `volatile sig_atomic_t` flag only; parent performs cleanup.

## 6. Memory model & metrics
- **Variable partition + splitting**: when a process fits a free block, the block is split into `[allocated][remaining free hole]`.
- No automatic coalescing (kept simple to show external fragmentation).
- **Allocated/Failed**: processes successfully/unsuccessfully placed.
- **External Fragmentation Index (EFI)**: `EFI = 1 - (LargestFreeBlock / TotalFreeMemory)` (0 when no free memory). Larger => free memory is more fragmented.
- **Execution Time**: per-algorithm time measured inside child (ms).
- **Total Parallel Wall Time**: parent-measured time from fork start to all results collected (includes fork/pipe/wait overhead).

## 7. Default dataset (report example)
Blocks (KB): `100, 500, 200, 300, 600`  
Processes (KB): `P1=212, P2=417, P3=112, P4=426`

| Algorithm  | P1 | P2 | P3 | P4 | Success |
|------------|----|----|----|----|---------|
| First Fit  | B2 | B5 | B2-r | FAILED | 3/4 |
| Next Fit   | B2 | B5 | B5-r | FAILED | 3/4 |
| Best Fit   | B4 | B2 | B3 | B5 | 4/4 |
| Worst Fit  | B5 | B2 | B5-r | FAILED | 3/4 |

(`*-r` means the remaining hole after a split.)

## 8. Environment variables
```bash
export MAX_BLOCKS=100
export MAX_PROCESSES=100
export OUTPUT_DIR=results
./memsim
```

## 9. Process limit experiment (optional, for report)
```bash
ulimit -a
ulimit -t 5   # limit CPU seconds (experiment)
./memsim
```
Use this as an environment/limits observation; the program itself does not require hitting limits.

## 10. Notes for defense
- Show option 6: point out different PIDs and parent `waitpid()` status lines.
- Explain why Best Fit succeeds on the default case (keeps B5 large enough for P4).
- Explain why parallel wall time can be larger than sequential for small inputs (fork/IPC overhead).
