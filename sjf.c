/*
 * Exercise 1-a: Non-Preemptive SJF (Shortest Job First) Scheduling
 * OS Course - University of Birjand
 *
 * Input format:
 *   Enter number of processes: N
 *   Enter arrival and burst times:
 *   P1 AT BT
 *   ...
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX 100

typedef struct {
    char name[16];
    int arrival;
    int burst;
    int waiting;
    int turnaround;
    int completed;
    int start;
    int finish;
} Process;

int main(void) {
    int n;
    Process p[MAX];
    int order[MAX];
    int order_count = 0;

    printf("Enter number of processes: ");
    if (scanf("%d", &n) != 1 || n <= 0 || n > MAX) {
        fprintf(stderr, "Invalid number of processes\n");
        return 1;
    }

    printf("Enter arrival and burst times:\n");
    for (int i = 0; i < n; i++) {
        if (scanf("%15s %d %d", p[i].name, &p[i].arrival, &p[i].burst) != 3) {
            fprintf(stderr, "Invalid process input\n");
            return 1;
        }
        p[i].completed = 0;
        p[i].waiting = 0;
        p[i].turnaround = 0;
    }

    int time = 0;
    int done = 0;

    /* If no process has arrived yet, jump to earliest arrival */
    int earliest = p[0].arrival;
    for (int i = 1; i < n; i++) {
        if (p[i].arrival < earliest) earliest = p[i].arrival;
    }
    if (time < earliest) time = earliest;

    while (done < n) {
        int idx = -1;
        int best_burst = 1e9;

        for (int i = 0; i < n; i++) {
            if (!p[i].completed && p[i].arrival <= time) {
                if (p[i].burst < best_burst ||
                    (p[i].burst == best_burst &&
                     (idx == -1 || p[i].arrival < p[idx].arrival))) {
                    best_burst = p[i].burst;
                    idx = i;
                }
            }
        }

        if (idx == -1) {
            /* CPU idle: jump to next arrival */
            int next_arr = 1e9;
            for (int i = 0; i < n; i++) {
                if (!p[i].completed && p[i].arrival < next_arr)
                    next_arr = p[i].arrival;
            }
            time = next_arr;
            continue;
        }

        p[idx].start = time;
        p[idx].finish = time + p[idx].burst;
        p[idx].turnaround = p[idx].finish - p[idx].arrival;
        p[idx].waiting = p[idx].turnaround - p[idx].burst;
        p[idx].completed = 1;
        time = p[idx].finish;
        order[order_count++] = idx;
        done++;
    }

    printf("\nGantt Chart: ");
    for (int i = 0; i < order_count; i++) {
        printf("%s%s", p[order[i]].name, (i + 1 < order_count) ? ", " : "");
    }
    printf("\n");

    printf("Process    Waiting Time    Turnaround Time\n");
    double sum_w = 0, sum_t = 0;
    for (int i = 0; i < n; i++) {
        printf("%-10s %-15d %d\n", p[i].name, p[i].waiting, p[i].turnaround);
        sum_w += p[i].waiting;
        sum_t += p[i].turnaround;
    }

    printf("Average Waiting Time: %.2f\n", sum_w / n);
    printf("Average Turnaround Time: %.2f\n", sum_t / n);

    return 0;
}
