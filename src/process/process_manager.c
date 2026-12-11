#define _POSIX_C_SOURCE 200809L
#include "process_manager.h"
#include "ipc.h"
#include "signal_handler.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>

static AllocationResult run_algo(int algo_id, const SimInput *in) {
    switch (algo_id) {
        case ALGO_FIRST_FIT: return run_first_fit(in->blocks, in->block_count, in->procs, in->proc_count);
        case ALGO_NEXT_FIT:  return run_next_fit (in->blocks, in->block_count, in->procs, in->proc_count);
        case ALGO_BEST_FIT:  return run_best_fit (in->blocks, in->block_count, in->procs, in->proc_count);
        case ALGO_WORST_FIT: return run_worst_fit(in->blocks, in->block_count, in->procs, in->proc_count);
        default: {
            AllocationResult r;
            init_result(&r, algo_id, in->block_count, in->proc_count);
            return r;
        }
    }
}

static void print_child_banner(int algo_id) {
    printf("[CHILD] PID=%ld PPID=%ld -> %s\n",
           (long)getpid(), (long)getppid(), algo_name(algo_id));
    fflush(stdout);
}

int run_parallel(const SimInput *in, AllocationResult results[4], double *total_parallel_ms) {
    int pipes_fd[4][2];
    pid_t children[4] = {-1, -1, -1, -1};
    int algo_ids[4] = {ALGO_FIRST_FIT, ALGO_NEXT_FIT, ALGO_BEST_FIT, ALGO_WORST_FIT};
    double t0 = now_ms();

    for (int i = 0; i < 4; i++) memset(&results[i], 0, sizeof(results[i]));

    if (create_pipes(pipes_fd) == -1) return -1;

    for (int i = 0; i < 4; i++) {
        if (g_stop_requested) {
            /* don't fork more; close remaining pipes */
            close(pipes_fd[i][0]);
            close(pipes_fd[i][1]);
            pipes_fd[i][0] = pipes_fd[i][1] = -1;
            continue;
        }
        fflush(stdout);
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
            /* close this pipe and mark */
            close(pipes_fd[i][0]);
            close(pipes_fd[i][1]);
            pipes_fd[i][0] = pipes_fd[i][1] = -1;
            children[i] = -1;
            /* request stop for already created children */
            request_children_stop(children, i);
            continue;
        }
        if (pid == 0) {
            /* CHILD */
            /* close read ends of all, and write ends of others */
            for (int j = 0; j < 4; j++) {
                if (j == i) {
                    if (pipes_fd[j][0] != -1) close(pipes_fd[j][0]);
                } else {
                    if (pipes_fd[j][0] != -1) close(pipes_fd[j][0]);
                    if (pipes_fd[j][1] != -1) close(pipes_fd[j][1]);
                }
            }
            print_child_banner(algo_ids[i]);
            AllocationResult r = run_algo(algo_ids[i], in);
            r.pid = getpid();
            if (pipes_fd[i][1] != -1) {
                (void)send_result(pipes_fd[i][1], &r);
                close(pipes_fd[i][1]);
            }
            _exit(0);
        }
        /* PARENT */
        children[i] = pid;
        printf("[PARENT] Forked child %d: PID=%ld (%s)\n", i + 1, (long)pid, algo_name(algo_ids[i]));
        fflush(stdout);
    }

    /* Parent: close all write ends */
    for (int i = 0; i < 4; i++) {
        if (pipes_fd[i][1] != -1) {
            close(pipes_fd[i][1]);
            pipes_fd[i][1] = -1;
        }
    }

    /* Read results from each pipe (read before wait to avoid pipe-full deadlock; our struct is small so it's safe either way) */
    for (int i = 0; i < 4; i++) {
        if (pipes_fd[i][0] == -1) {
            /* pipe missing (fork failed before) */
            init_result(&results[i], algo_ids[i], in->block_count, in->proc_count);
            results[i].pid = -1;
            snprintf(results[i].algorithm_name, sizeof(results[i].algorithm_name), "%s", algo_name(algo_ids[i]));
            continue;
        }
        if (recv_result(pipes_fd[i][0], &results[i]) == -1) {
            /* failed to read; leave zeroed but set name */
            if (results[i].algorithm_id == 0) {
                init_result(&results[i], algo_ids[i], in->block_count, in->proc_count);
                results[i].pid = children[i];
            }
            fprintf(stderr, "[PARENT] Failed to read result for %s\n", algo_name(algo_ids[i]));
        }
        close(pipes_fd[i][0]);
        pipes_fd[i][0] = -1;
    }

    /* wait for all children */
    for (int i = 0; i < 4; i++) {
        if (children[i] <= 0) continue;
        int status = 0;
        pid_t w;
        do {
            w = waitpid(children[i], &status, 0);
        } while (w == -1 && errno == EINTR);

        if (w == -1) {
            perror("waitpid");
            continue;
        }
        if (WIFEXITED(status)) {
            printf("[PARENT] Child PID=%ld (%s) exited with status %d\n",
                   (long)w, algo_name(algo_ids[i]), WEXITSTATUS(status));
        } else if (WIFSIGNALED(status)) {
            printf("[PARENT] Child PID=%ld (%s) killed by signal %d\n",
                   (long)w, algo_name(algo_ids[i]), WTERMSIG(status));
        }
        fflush(stdout);
    }

    *total_parallel_ms = now_ms() - t0;
    for (int i = 0; i < 4; i++) results[i].total_parallel_time_ms = *total_parallel_ms;
    return g_stop_requested ? -2 : 0;
}

int run_sequential(const SimInput *in, AllocationResult results[4], double *total_seq_ms) {
    double t0 = now_ms();
    results[0] = run_first_fit(in->blocks, in->block_count, in->procs, in->proc_count);
    results[1] = run_next_fit (in->blocks, in->block_count, in->procs, in->proc_count);
    results[2] = run_best_fit (in->blocks, in->block_count, in->procs, in->proc_count);
    results[3] = run_worst_fit(in->blocks, in->block_count, in->procs, in->proc_count);
    *total_seq_ms = now_ms() - t0;
    for (int i = 0; i < 4; i++) results[i].total_parallel_time_ms = *total_seq_ms;
    return 0;
}
