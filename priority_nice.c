/*
 * Exercise 2: Effect of nice/priority on process scheduling (Linux)
 * OS Course - University of Birjand
 *
 * Creates 3 child processes with different nice values, runs heavy
 * computation, measures wall-clock time, and reports which is fastest.
 *
 * Must be run on Linux. On multi-core CPUs all children are pinned to
 * the same CPU so priority differences are observable under contention.
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <sys/resource.h>
#include <errno.h>
#include <string.h>

#ifdef __linux__
#include <sched.h>
#endif

#define NUM_CHILDREN 3
/* Large enough to keep CPU busy for a few seconds under contention */
#define WORK_LIMIT 800000000ULL

typedef struct {
    int nice_value;
    const char *label;
} ChildSpec;

static double now_sec(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return tv.tv_sec + tv.tv_usec / 1000000.0;
}

static volatile unsigned long long sink;

static void heavy_work(void) {
    unsigned long long sum = 0;
    for (unsigned long long i = 0; i < WORK_LIMIT; i++) {
        sum += i;
        if ((i & 0xFFFFF) == 0) {
            /* touch sink so compiler cannot eliminate the loop */
            sink = sum;
        }
    }
    sink = sum;
}

static void pin_to_cpu0(void) {
#ifdef __linux__
    cpu_set_t set;
    CPU_ZERO(&set);
    CPU_SET(0, &set);
    if (sched_setaffinity(0, sizeof(set), &set) != 0) {
        perror("sched_setaffinity");
    }
#endif
}

int main(void) {
    /*
     * Process 1: medium priority  (nice =  0)
     * Process 2: lowest priority  (nice = 10)
     * Process 3: highest priority (nice = -5)  — may need root; fallback 0
     */
    ChildSpec specs[NUM_CHILDREN] = {
        {  0, "Process 1"},
        { 10, "Process 2"},
        { -5, "Process 3"},
    };

    pid_t pids[NUM_CHILDREN];
    int pipes[NUM_CHILDREN][2];
    double elapsed[NUM_CHILDREN];
    int used_nice[NUM_CHILDREN];

    printf("Starting priority/nice demonstration (Linux)\n");
    printf("Pinning all children to CPU 0 for fair comparison...\n\n");

    for (int i = 0; i < NUM_CHILDREN; i++) {
        if (pipe(pipes[i]) != 0) {
            perror("pipe");
            return 1;
        }
    }

    for (int i = 0; i < NUM_CHILDREN; i++) {
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork");
            return 1;
        }
        if (pid == 0) {
            /* Child */
            close(pipes[i][0]);
            for (int j = 0; j < NUM_CHILDREN; j++) {
                if (j != i) {
                    close(pipes[j][0]);
                    close(pipes[j][1]);
                }
            }

            pin_to_cpu0();

            int applied = specs[i].nice_value;
            errno = 0;
            int ret = nice(specs[i].nice_value);
            if (ret == -1 && errno != 0) {
                /* nice(-5) often fails without root; try best-effort */
                fprintf(stderr,
                        "%s: nice(%d) failed (%s); using nice(0)\n",
                        specs[i].label, specs[i].nice_value, strerror(errno));
                errno = 0;
                nice(0);
                applied = 0;
            } else {
                applied = getpriority(PRIO_PROCESS, 0);
            }

            double t0 = now_sec();
            heavy_work();
            double t1 = now_sec();
            double dt = t1 - t0;

            /* Send elapsed time and applied nice back to parent */
            char buf[64];
            int len = snprintf(buf, sizeof(buf), "%.6f %d", dt, applied);
            write(pipes[i][1], buf, (size_t)len);
            close(pipes[i][1]);
            _exit(0);
        }
        /* Parent */
        pids[i] = pid;
        close(pipes[i][1]);
    }

    for (int i = 0; i < NUM_CHILDREN; i++) {
        char buf[64] = {0};
        ssize_t n = read(pipes[i][0], buf, sizeof(buf) - 1);
        close(pipes[i][0]);
        if (n > 0) {
            sscanf(buf, "%lf %d", &elapsed[i], &used_nice[i]);
        } else {
            elapsed[i] = -1;
            used_nice[i] = specs[i].nice_value;
        }
        int status;
        waitpid(pids[i], &status, 0);
    }

    int fastest = 0;
    for (int i = 0; i < NUM_CHILDREN; i++) {
        printf("%s (Priority = %d): %.2f s\n",
               specs[i].label, used_nice[i], elapsed[i]);
        if (elapsed[i] >= 0 && elapsed[i] < elapsed[fastest])
            fastest = i;
    }
    printf("Fastest process: %s\n", specs[fastest].label);

    printf("\nComparison:\n");
    printf("  Lower nice value => higher scheduling priority => usually shorter time\n");
    printf("  under CPU contention (all pinned to one core).\n");

    return 0;
}
