/*
 * Exercise 1-b: Round Robin Scheduling
 * OS Course - University of Birjand
 *
 * Input format:
 *   Enter number of processes: N
 *   Enter arrival and burst times:
 *   P1 AT BT
 *   ...
 *   Enter time quantum: Q
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX 100

typedef struct {
    char name[16];
    int arrival;
    int burst;
    int remaining;
    int waiting;
    int turnaround;
    int finish;
    int started;
} Process;

int main(void) {
    int n, quantum;
    Process p[MAX];
    char gantt[MAX * 4][16];
    int gantt_len = 0;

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
        p[i].remaining = p[i].burst;
        p[i].waiting = 0;
        p[i].turnaround = 0;
        p[i].finish = 0;
        p[i].started = 0;
    }

    printf("Enter time quantum: ");
    if (scanf("%d", &quantum) != 1 || quantum <= 0) {
        fprintf(stderr, "Invalid time quantum\n");
        return 1;
    }

    int queue[MAX * 20];
    int front = 0, rear = 0;
    int in_queue[MAX] = {0};
    int time = 0;
    int done = 0;
    int completed[MAX] = {0};

    /* Jump to first arrival if needed */
    int earliest = p[0].arrival;
    for (int i = 1; i < n; i++) {
        if (p[i].arrival < earliest) earliest = p[i].arrival;
    }
    time = earliest;

    /* Enqueue processes that arrive at start time */
    for (int i = 0; i < n; i++) {
        if (p[i].arrival <= time && !in_queue[i]) {
            queue[rear++] = i;
            in_queue[i] = 1;
        }
    }

    while (done < n) {
        if (front == rear) {
            /* Idle: find next arrival */
            int next_arr = 1e9;
            for (int i = 0; i < n; i++) {
                if (!completed[i] && p[i].arrival < next_arr)
                    next_arr = p[i].arrival;
            }
            time = next_arr;
            for (int i = 0; i < n; i++) {
                if (!completed[i] && !in_queue[i] && p[i].arrival <= time) {
                    queue[rear++] = i;
                    in_queue[i] = 1;
                }
            }
            continue;
        }

        int idx = queue[front++];
        in_queue[idx] = 0;

        int run = (p[idx].remaining < quantum) ? p[idx].remaining : quantum;
        strcpy(gantt[gantt_len++], p[idx].name);

        int start_slice = time;
        time += run;
        p[idx].remaining -= run;

        /* Enqueue newly arrived processes during this slice (arrival > start_slice and <= time)
           Standard RR: processes arriving during the current quantum join the ready queue
           before the current process is re-queued (if it still has remaining time). */
        for (int i = 0; i < n; i++) {
            if (!completed[i] && !in_queue[i] && i != idx &&
                p[i].arrival > start_slice && p[i].arrival <= time) {
                queue[rear++] = i;
                in_queue[i] = 1;
            }
        }
        /* Also catch processes that arrived at or before start but somehow not queued */
        for (int i = 0; i < n; i++) {
            if (!completed[i] && !in_queue[i] && i != idx &&
                p[i].arrival <= time && p[i].remaining > 0) {
                queue[rear++] = i;
                in_queue[i] = 1;
            }
        }

        if (p[idx].remaining == 0) {
            completed[idx] = 1;
            p[idx].finish = time;
            p[idx].turnaround = p[idx].finish - p[idx].arrival;
            p[idx].waiting = p[idx].turnaround - p[idx].burst;
            done++;
        } else {
            queue[rear++] = idx;
            in_queue[idx] = 1;
        }
    }

    printf("\nGantt Chart: ");
    for (int i = 0; i < gantt_len; i++) {
        printf("%s%s", gantt[i], (i + 1 < gantt_len) ? ", " : "");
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
