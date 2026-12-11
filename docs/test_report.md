# Test Report

## Test Case 1 - Normal Allocation (default)
**Input**
- Blocks: 100, 500, 200, 300, 600 (KB)
- Processes: P1=212, P2=417, P3=112, P4=426 (KB)

**Actual result (program)**
| Algorithm | P1 | P2 | P3 | P4 | OK | Fail | EFI |
|---|---|---|---|---|---:|---:|---:|
| First Fit | B2 | B5 | B2-r | FAILED | 3 | 1 | 0.6872 |
| Next Fit  | B2 | B5 | B5-r | FAILED | 3 | 1 | 0.6872 |
| Best Fit  | B4 | B2 | B3   | B5     | 4 | 0 | 0.6735 |
| Worst Fit | B5 | B2 | B5-r | FAILED | 3 | 1 | 0.6872 |

**Notes**
- Best Fit succeeds for all processes because it preserves B5 for P4.
- Next Fit allocates P3 to `B5-r` (the remainder after allocating P2 in B5) because it continues scanning from the last allocation position; this is the correct Next Fit behavior for this implementation.
- The plan's draft table listed Next Fit P3 as `B2-r`; actual run confirms `B5-r`. This is a good point to mention in defense (shows you verified by running).

## Test Case 2 - Insufficient Memory
**Input**
- Blocks: 100, 200, 150
- Processes: 300, 120, 250, 80

**Expected behavior**
- Some processes fail due to no sufficiently large free hole.
- Program reports FAILED rows, no crash.

## Test Case 3 - External Fragmentation
**Input**
- Blocks: 100, 100, 100, 100
- Processes: 90, 90, 90, 90, 50

**Expected behavior**
- 4 allocated, 1 failed.
- Total free = 40 KB but split into 4x10 KB holes.
- LargestFreeBlock = 10 KB => EFI = 1 - 10/40 = 0.75 (high external fragmentation).
- Demonstrates: enough total free memory, but not contiguous.

## Parallel vs Sequential (small input)
Observed on default dataset (local run):
- Sequential wall time: ~0.015 ms
- Parallel wall time (fork+pipe+wait): ~0.35 ms

Conclusion: for tiny workloads, OS process/IPC overhead dominates. The parallel mode is valuable for demonstrating OS concepts, not for speedup on this input size.
