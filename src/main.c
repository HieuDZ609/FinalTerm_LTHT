#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>

#include "algorithms/allocation.h"
#include "input.h"
#include "process/process_manager.h"
#include "process/signal_handler.h"
#include "analyzer/analyzer.h"
#include "export/export.h"

static void print_banner(void) {
    printf("============================================\n");
    printf("   MEMORY ALLOCATION ALGORITHMS SIMULATOR\n");
    printf("   First Fit | Next Fit | Best Fit | Worst Fit\n");
    printf("   Process + IPC (fork/pipe/waitpid) Demo\n");
    printf("============================================\n");
}

static void print_menu(void) {
    printf("\n---------------- MENU ----------------\n");
    printf("1. Enter memory blocks\n");
    printf("2. Enter processes\n");
    printf("3. Load default dataset\n");
    printf("4. Show current input\n");
    printf("5. Run SEQUENTIAL (baseline)\n");
    printf("6. Run PARALLEL (4 child processes + pipe)\n");
    printf("7. Run BOTH and compare times\n");
    printf("8. Export last results\n");
    printf("0. Exit\n");
    printf("Select: ");
}

static void clear_stdin_line(void) {
    int c; while ((c = getchar()) != '\n' && c != EOF) {}
}

static int has_input(const SimInput *in) {
    return in->block_count > 0 && in->proc_count > 0;
}

static void show_env_info(const char *out_dir, int max_blocks, int max_procs) {
    printf("\n[ENV] MAX_BLOCKS=%d MAX_PROCESSES=%d OUTPUT_DIR=%s\n", max_blocks, max_procs, out_dir);
    printf("[ENV] You can override: export MAX_BLOCKS=100 MAX_PROCESSES=100 OUTPUT_DIR=results\n");
}

int main(void) {
    SimInput in;
    AllocationResult last_results[4];
    int has_results = 0;
    int last_was_parallel = 0;
    double last_parallel_ms = 0.0;
    double last_sequential_ms = 0.0;
    int ran_sequential = 0;
    char out_dir[256];

    memset(&in, 0, sizeof(in));
    memset(last_results, 0, sizeof(last_results));

    in.max_blocks = get_env_int("MAX_BLOCKS", MAX_BLOCKS);
    in.max_procs  = get_env_int("MAX_PROCESSES", MAX_PROCESSES);
    if (in.max_blocks > MAX_BLOCKS) in.max_blocks = MAX_BLOCKS;
    if (in.max_procs > MAX_PROCESSES) in.max_procs = MAX_PROCESSES;

    const char *env_out = getenv("OUTPUT_DIR");
    if (env_out && env_out[0] != '\0') snprintf(out_dir, sizeof(out_dir), "%s", env_out);
    else snprintf(out_dir, sizeof(out_dir), "results");

    if (setup_signal_handlers() == -1) {
        fprintf(stderr, "Failed to setup signal handlers.\n");
        return 1;
    }

    print_banner();
    show_env_info(out_dir, in.max_blocks, in.max_procs);
    load_default_input(in.blocks, &in.block_count, in.procs, &in.proc_count);
    print_input(in.blocks, in.block_count, in.procs, in.proc_count);

    for (;;) {
        int choice;
        if (g_stop_requested) {
            printf("\n[MAIN] Stop requested (%s). Exiting safely.\n", stop_reason());
            break;
        }
        print_menu();
        if (scanf("%d", &choice) != 1) {
            if (g_stop_requested) {
                printf("\n[MAIN] Interrupted. Exiting safely.\n");
                break;
            }
            clear_stdin_line();
            printf("Invalid choice.\n");
            continue;
        }

        switch (choice) {
            case 1:
                if (input_blocks(in.blocks, &in.block_count, in.max_blocks) != 0)
                    printf("Block input failed. Keeping previous data.\n");
                break;
            case 2:
                if (input_processes(in.procs, &in.proc_count, in.max_procs) != 0)
                    printf("Process input failed. Keeping previous data.\n");
                break;
            case 3:
                load_default_input(in.blocks, &in.block_count, in.procs, &in.proc_count);
                print_input(in.blocks, in.block_count, in.procs, in.proc_count);
                break;
            case 4:
                if (!has_input(&in)) printf("No input data.\n");
                else print_input(in.blocks, in.block_count, in.procs, in.proc_count);
                break;
            case 5: {
                if (!has_input(&in)) { printf("Please input blocks and processes first.\n"); break; }
                double seq_ms = 0.0;
                printf("\n[MODE] SEQUENTIAL (single process, baseline)\n");
                run_sequential(&in, last_results, &seq_ms);
                last_sequential_ms = seq_ms;
                ran_sequential = 1;
                has_results = 1;
                last_was_parallel = 0;
                for (int i = 0; i < 4; i++) {
                    last_results[i].total_parallel_time_ms = seq_ms; /* reuse field as wall time */
                    print_result_detail(&last_results[i], in.procs);
                }
                print_comparison_table(last_results, in.procs, in.proc_count);
                printf("Sequential wall time: %.4f ms\n", seq_ms);
                break;
            }
            case 6: {
                if (!has_input(&in)) { printf("Please input blocks and processes first.\n"); break; }
                double par_ms = 0.0;
                printf("\n[MODE] PARALLEL (4 child processes via fork + pipe + waitpid)\n");
                printf("[PARENT] PID=%ld\n", (long)getpid());
                int rc = run_parallel(&in, last_results, &par_ms);
                last_parallel_ms = par_ms;
                has_results = 1;
                last_was_parallel = 1;
                if (rc == -2) printf("[MAIN] Run interrupted by signal.\n");
                for (int i = 0; i < 4; i++) print_result_detail(&last_results[i], in.procs);
                print_comparison_table(last_results, in.procs, in.proc_count);
                printf("Parallel wall time (fork -> collect): %.4f ms\n", par_ms);
                break;
            }
            case 7: {
                if (!has_input(&in)) { printf("Please input blocks and processes first.\n"); break; }
                AllocationResult seq_res[4], par_res[4];
                double seq_ms = 0.0, par_ms = 0.0;
                printf("\n[MODE] BOTH (sequential baseline then parallel)\n");
                run_sequential(&in, seq_res, &seq_ms);
                printf("\n--- Sequential baseline ---\n");
                print_comparison_table(seq_res, in.procs, in.proc_count);
                printf("Sequential wall time: %.4f ms\n", seq_ms);

                printf("\n--- Parallel (fork/pipe/waitpid) ---\n");
                printf("[PARENT] PID=%ld\n", (long)getpid());
                int rc = run_parallel(&in, par_res, &par_ms);
                if (rc == -2) printf("[MAIN] Parallel run interrupted by signal.\n");
                print_comparison_table(par_res, in.procs, in.proc_count);
                printf("Parallel wall time (fork -> collect): %.4f ms\n", par_ms);

                printf("\n=== Time comparison ===\n");
                printf("Sequential wall time : %.4f ms\n", seq_ms);
                printf("Parallel wall time   : %.4f ms\n", par_ms);
                if (par_ms > 0.0) printf("Ratio (seq/par)      : %.4f\n", seq_ms / par_ms);
                printf("Note: With small datasets, process/IPC overhead can dominate algorithm time.\n");

                /* keep parallel as last results (more interesting for report) */
                memcpy(last_results, par_res, sizeof(last_results));
                last_parallel_ms = par_ms;
                last_sequential_ms = seq_ms;
                ran_sequential = 1;
                has_results = 1;
                last_was_parallel = 1;
                break;
            }
            case 8:
                if (!has_results) { printf("No results to export. Run an algorithm first.\n"); break; }
                if (export_results(out_dir, last_results, in.blocks, in.block_count, in.procs, in.proc_count,
                                   last_was_parallel ? last_parallel_ms : last_sequential_ms,
                                   last_sequential_ms, ran_sequential) == 0) {
                    printf("Export done.\n");
                } else {
                    printf("Export failed.\n");
                }
                break;
            case 0:
                printf("Bye.\n");
                return 0;
            default:
                printf("Invalid option.\n");
        }
    }

    /* if interrupted, try to be graceful */
    if (g_stop_requested) {
        printf("[MAIN] Cleanup complete. Bye.\n");
    }
    return 0;
}
