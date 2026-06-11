#include "os_design.h"

#include <limits.h>
#include <stdio.h>
#include <string.h>

#define IDLE_PID (-1)

typedef struct {
    int pid;
    int arrival;
    int burst;
    int priority;
    int remaining;
    int start;
    int finish;
    int completed;
} Process;

typedef struct {
    int pid;
    int start;
    int end;
} Segment;

typedef struct {
    Process processes[MAX_PROCESSES];
    int process_count;
    Segment timeline[MAX_SEGMENTS];
    int timeline_count;
    int context_switches;
    double avg_turnaround;
    double avg_waiting;
    double avg_response;
    double avg_weighted_turnaround;
    double cpu_utilization;
} ScheduleResult;

static int min_int(int a, int b)
{
    return a < b ? a : b;
}

static void add_segment(ScheduleResult *result, int pid, int start, int end)
{
    Segment *last;

    if (end <= start) {
        return;
    }

    if (result->timeline_count > 0) {
        last = &result->timeline[result->timeline_count - 1];
        if (last->pid == pid && last->end == start) {
            last->end = end;
            return;
        }
    }

    if (result->timeline_count >= MAX_SEGMENTS) {
        return;
    }

    result->timeline[result->timeline_count].pid = pid;
    result->timeline[result->timeline_count].start = start;
    result->timeline[result->timeline_count].end = end;
    result->timeline_count++;
}

static void prepare_result(ScheduleResult *result, const Process input[], int n)
{
    int i;

    memset(result, 0, sizeof(*result));
    result->process_count = n;
    for (i = 0; i < n; i++) {
        result->processes[i] = input[i];
        result->processes[i].remaining = input[i].burst;
        result->processes[i].start = -1;
        result->processes[i].finish = 0;
        result->processes[i].completed = 0;
    }
}

static void sort_indices_by_arrival(const Process processes[], int n, int order[])
{
    int i;

    for (i = 0; i < n; i++) {
        int j = i;
        int current = i;

        while (j > 0) {
            int prev = order[j - 1];
            if (processes[prev].arrival < processes[current].arrival) {
                break;
            }
            if (processes[prev].arrival == processes[current].arrival &&
                processes[prev].pid < processes[current].pid) {
                break;
            }
            order[j] = order[j - 1];
            j--;
        }
        order[j] = current;
    }
}

static void compute_metrics(ScheduleResult *result)
{
    int i;
    int last_pid = IDLE_PID;
    int first_arrival = INT_MAX;
    int finish_time = 0;
    int busy_time = 0;
    double total_turnaround = 0.0;
    double total_waiting = 0.0;
    double total_response = 0.0;
    double total_weighted = 0.0;

    for (i = 0; i < result->timeline_count; i++) {
        int pid = result->timeline[i].pid;

        if (pid != IDLE_PID) {
            if (last_pid != IDLE_PID && pid != last_pid) {
                result->context_switches++;
            }
            last_pid = pid;
            busy_time += result->timeline[i].end - result->timeline[i].start;
        }
        finish_time = result->timeline[i].end;
    }

    for (i = 0; i < result->process_count; i++) {
        int turnaround = result->processes[i].finish - result->processes[i].arrival;
        int waiting = turnaround - result->processes[i].burst;
        int response = result->processes[i].start - result->processes[i].arrival;

        if (result->processes[i].arrival < first_arrival) {
            first_arrival = result->processes[i].arrival;
        }

        total_turnaround += turnaround;
        total_waiting += waiting;
        total_response += response;
        total_weighted += (double)turnaround / result->processes[i].burst;
    }

    if (result->process_count > 0) {
        result->avg_turnaround = total_turnaround / result->process_count;
        result->avg_waiting = total_waiting / result->process_count;
        result->avg_response = total_response / result->process_count;
        result->avg_weighted_turnaround = total_weighted / result->process_count;
    }

    if (finish_time > first_arrival) {
        result->cpu_utilization = (double)busy_time * 100.0 / (finish_time - first_arrival);
    } else {
        result->cpu_utilization = 100.0;
    }
}

static void print_result(const char *name, const ScheduleResult *result)
{
    int i;

    printf("\n---- %s ----\n", name);
    printf("Timeline:\n");
    for (i = 0; i < result->timeline_count; i++) {
        if (result->timeline[i].pid == IDLE_PID) {
            printf("[%d,%d] IDLE  ", result->timeline[i].start, result->timeline[i].end);
        } else {
            printf("[%d,%d] P%d  ", result->timeline[i].start, result->timeline[i].end,
                   result->timeline[i].pid);
        }
    }
    printf("\n\n");

    printf("PID  Arrive  Burst  Prio  Start  Finish  Turnaround  Waiting  Response  WTurn\n");
    for (i = 0; i < result->process_count; i++) {
        int turnaround = result->processes[i].finish - result->processes[i].arrival;
        int waiting = turnaround - result->processes[i].burst;
        int response = result->processes[i].start - result->processes[i].arrival;

        printf("P%-3d %-7d %-6d %-5d %-6d %-7d %-11d %-8d %-9d %.2f\n",
               result->processes[i].pid,
               result->processes[i].arrival,
               result->processes[i].burst,
               result->processes[i].priority,
               result->processes[i].start,
               result->processes[i].finish,
               turnaround,
               waiting,
               response,
               (double)turnaround / result->processes[i].burst);
    }

    printf("Average turnaround: %.2f\n", result->avg_turnaround);
    printf("Average weighted turnaround: %.2f\n", result->avg_weighted_turnaround);
    printf("Average waiting: %.2f\n", result->avg_waiting);
    printf("Average response: %.2f\n", result->avg_response);
    printf("Context switches: %d\n", result->context_switches);
    printf("CPU utilization: %.2f%%\n", result->cpu_utilization);
}

static ScheduleResult schedule_fcfs(const Process input[], int n)
{
    ScheduleResult result;
    int order[MAX_PROCESSES];
    int time = 0;
    int i;

    prepare_result(&result, input, n);
    sort_indices_by_arrival(result.processes, n, order);

    for (i = 0; i < n; i++) {
        int idx = order[i];

        if (time < result.processes[idx].arrival) {
            add_segment(&result, IDLE_PID, time, result.processes[idx].arrival);
            time = result.processes[idx].arrival;
        }

        result.processes[idx].start = time;
        add_segment(&result, result.processes[idx].pid, time, time + result.processes[idx].burst);
        time += result.processes[idx].burst;
        result.processes[idx].finish = time;
        result.processes[idx].remaining = 0;
        result.processes[idx].completed = 1;
    }

    compute_metrics(&result);
    return result;
}

static ScheduleResult schedule_sjf(const Process input[], int n)
{
    ScheduleResult result;
    int completed = 0;
    int time = 0;

    prepare_result(&result, input, n);

    while (completed < n) {
        int i;
        int choice = -1;
        int next_arrival = INT_MAX;

        for (i = 0; i < n; i++) {
            if (!result.processes[i].completed) {
                if (result.processes[i].arrival <= time) {
                    if (choice == -1 ||
                        result.processes[i].burst < result.processes[choice].burst ||
                        (result.processes[i].burst == result.processes[choice].burst &&
                         result.processes[i].arrival < result.processes[choice].arrival) ||
                        (result.processes[i].burst == result.processes[choice].burst &&
                         result.processes[i].arrival == result.processes[choice].arrival &&
                         result.processes[i].pid < result.processes[choice].pid)) {
                        choice = i;
                    }
                } else if (result.processes[i].arrival < next_arrival) {
                    next_arrival = result.processes[i].arrival;
                }
            }
        }

        if (choice == -1) {
            add_segment(&result, IDLE_PID, time, next_arrival);
            time = next_arrival;
            continue;
        }

        result.processes[choice].start = time;
        add_segment(&result, result.processes[choice].pid, time,
                    time + result.processes[choice].burst);
        time += result.processes[choice].burst;
        result.processes[choice].finish = time;
        result.processes[choice].remaining = 0;
        result.processes[choice].completed = 1;
        completed++;
    }

    compute_metrics(&result);
    return result;
}

static ScheduleResult schedule_priority(const Process input[], int n)
{
    ScheduleResult result;
    int completed = 0;
    int time = 0;

    prepare_result(&result, input, n);

    while (completed < n) {
        int i;
        int choice = -1;
        int next_arrival = INT_MAX;

        for (i = 0; i < n; i++) {
            if (!result.processes[i].completed) {
                if (result.processes[i].arrival <= time) {
                    if (choice == -1 ||
                        result.processes[i].priority < result.processes[choice].priority ||
                        (result.processes[i].priority == result.processes[choice].priority &&
                         result.processes[i].arrival < result.processes[choice].arrival) ||
                        (result.processes[i].priority == result.processes[choice].priority &&
                         result.processes[i].arrival == result.processes[choice].arrival &&
                         result.processes[i].pid < result.processes[choice].pid)) {
                        choice = i;
                    }
                } else if (result.processes[i].arrival < next_arrival) {
                    next_arrival = result.processes[i].arrival;
                }
            }
        }

        if (choice == -1) {
            add_segment(&result, IDLE_PID, time, next_arrival);
            time = next_arrival;
            continue;
        }

        result.processes[choice].start = time;
        add_segment(&result, result.processes[choice].pid, time,
                    time + result.processes[choice].burst);
        time += result.processes[choice].burst;
        result.processes[choice].finish = time;
        result.processes[choice].remaining = 0;
        result.processes[choice].completed = 1;
        completed++;
    }

    compute_metrics(&result);
    return result;
}

static int enqueue(int queue[], int *tail, int value)
{
    if (*tail >= MAX_SEGMENTS) {
        return 0;
    }
    queue[*tail] = value;
    (*tail)++;
    return 1;
}

static void enqueue_arrivals(ScheduleResult *result, const int order[], int n,
                             int *next_arrival_index, int time, int queue[],
                             int *tail)
{
    while (*next_arrival_index < n &&
           result->processes[order[*next_arrival_index]].arrival <= time) {
        (void)enqueue(queue, tail, order[*next_arrival_index]);
        (*next_arrival_index)++;
    }
}

static ScheduleResult schedule_rr(const Process input[], int n, int quantum)
{
    ScheduleResult result;
    int order[MAX_PROCESSES];
    int queue[MAX_SEGMENTS];
    int head = 0;
    int tail = 0;
    int next_arrival_index = 0;
    int completed = 0;
    int time = 0;

    prepare_result(&result, input, n);
    sort_indices_by_arrival(result.processes, n, order);

    while (completed < n) {
        int idx;
        int run_time;

        enqueue_arrivals(&result, order, n, &next_arrival_index, time, queue, &tail);
        if (head == tail) {
            if (next_arrival_index >= n) {
                break;
            }
            int next_time = result.processes[order[next_arrival_index]].arrival;
            add_segment(&result, IDLE_PID, time, next_time);
            time = next_time;
            continue;
        }

        idx = queue[head++];
        if (result.processes[idx].remaining <= 0) {
            continue;
        }
        if (result.processes[idx].start < 0) {
            result.processes[idx].start = time;
        }

        run_time = min_int(quantum, result.processes[idx].remaining);
        add_segment(&result, result.processes[idx].pid, time, time + run_time);
        time += run_time;
        result.processes[idx].remaining -= run_time;

        enqueue_arrivals(&result, order, n, &next_arrival_index, time, queue, &tail);
        if (result.processes[idx].remaining > 0) {
            (void)enqueue(queue, &tail, idx);
        } else {
            result.processes[idx].finish = time;
            result.processes[idx].completed = 1;
            completed++;
        }
    }

    compute_metrics(&result);
    return result;
}

static int adaptive_quantum(const ScheduleResult *result, const int queue[],
                            int head, int tail, int current_idx,
                            int min_quantum, int max_quantum)
{
    int total = result->processes[current_idx].remaining;
    int count = 1;
    int i;
    int q;

    for (i = head; i < tail; i++) {
        int idx = queue[i];
        if (result->processes[idx].remaining > 0) {
            total += result->processes[idx].remaining;
            count++;
        }
    }

    q = (total + count - 1) / count;
    if (q < min_quantum) {
        q = min_quantum;
    }
    if (q > max_quantum) {
        q = max_quantum;
    }
    return q;
}

static ScheduleResult schedule_arr(const Process input[], int n,
                                   int min_quantum, int max_quantum)
{
    ScheduleResult result;
    int order[MAX_PROCESSES];
    int queue[MAX_SEGMENTS];
    int head = 0;
    int tail = 0;
    int next_arrival_index = 0;
    int completed = 0;
    int time = 0;

    prepare_result(&result, input, n);
    sort_indices_by_arrival(result.processes, n, order);

    while (completed < n) {
        int idx;
        int q;
        int run_time;

        enqueue_arrivals(&result, order, n, &next_arrival_index, time, queue, &tail);
        if (head == tail) {
            if (next_arrival_index >= n) {
                break;
            }
            int next_time = result.processes[order[next_arrival_index]].arrival;
            add_segment(&result, IDLE_PID, time, next_time);
            time = next_time;
            continue;
        }

        idx = queue[head++];
        if (result.processes[idx].remaining <= 0) {
            continue;
        }
        if (result.processes[idx].start < 0) {
            result.processes[idx].start = time;
        }

        q = adaptive_quantum(&result, queue, head, tail, idx, min_quantum, max_quantum);
        if (next_arrival_index < n) {
            int until_next_arrival =
                result.processes[order[next_arrival_index]].arrival - time;
            if (until_next_arrival > 0 && until_next_arrival < q) {
                q = until_next_arrival;
            }
        }
        run_time = min_int(q, result.processes[idx].remaining);
        add_segment(&result, result.processes[idx].pid, time, time + run_time);
        time += run_time;
        result.processes[idx].remaining -= run_time;

        enqueue_arrivals(&result, order, n, &next_arrival_index, time, queue, &tail);
        if (result.processes[idx].remaining > 0) {
            (void)enqueue(queue, &tail, idx);
        } else {
            result.processes[idx].finish = time;
            result.processes[idx].completed = 1;
            completed++;
        }
    }

    compute_metrics(&result);
    return result;
}

static int load_demo_processes(Process processes[])
{
    const int data[][4] = {
        {0, 8, 3, 1},
        {1, 4, 1, 2},
        {2, 9, 4, 3},
        {3, 5, 2, 4},
        {6, 2, 1, 5}
    };
    int i;
    int n = (int)(sizeof(data) / sizeof(data[0]));

    for (i = 0; i < n; i++) {
        processes[i].arrival = data[i][0];
        processes[i].burst = data[i][1];
        processes[i].priority = data[i][2];
        processes[i].pid = data[i][3];
        processes[i].remaining = processes[i].burst;
        processes[i].start = -1;
        processes[i].finish = 0;
        processes[i].completed = 0;
    }

    return n;
}

static int input_processes(Process processes[])
{
    int i;
    int n = read_int("Process count (1-32): ", 1, MAX_PROCESSES);

    printf("Priority rule: smaller number means higher priority.\n");
    for (i = 0; i < n; i++) {
        printf("\nProcess P%d\n", i + 1);
        processes[i].pid = i + 1;
        processes[i].arrival = read_int("Arrival time: ", 0, 100000);
        processes[i].burst = read_int("Burst time: ", 1, 100000);
        processes[i].priority = read_int("Priority: ", 0, 100000);
        processes[i].remaining = processes[i].burst;
        processes[i].start = -1;
        processes[i].finish = 0;
        processes[i].completed = 0;
    }

    return n;
}

static void print_summary_line(const char *name, const ScheduleResult *result)
{
    printf("%-12s %10.2f %10.2f %10.2f %10.2f %10d %9.2f%%\n",
           name,
           result->avg_turnaround,
           result->avg_weighted_turnaround,
           result->avg_waiting,
           result->avg_response,
           result->context_switches,
           result->cpu_utilization);
}

static void compare_algorithms(const Process processes[], int n)
{
    ScheduleResult fcfs = schedule_fcfs(processes, n);
    ScheduleResult sjf = schedule_sjf(processes, n);
    ScheduleResult rr = schedule_rr(processes, n, 3);
    ScheduleResult priority = schedule_priority(processes, n);
    ScheduleResult arr = schedule_arr(processes, n, 2, 6);

    printf("\nComparison summary (RR q=3, ARR q=[2,6]):\n");
    printf("%-12s %10s %10s %10s %10s %10s %10s\n",
           "Algorithm", "TAT", "WTAT", "Waiting", "Response", "Switches", "CPU");
    print_summary_line("FCFS", &fcfs);
    print_summary_line("SJF", &sjf);
    print_summary_line("RR", &rr);
    print_summary_line("Priority", &priority);
    print_summary_line("ARR", &arr);

    print_result("ARR extension detail", &arr);
}

static void run_one_algorithm(const Process processes[], int n)
{
    int choice;
    ScheduleResult result;

    printf("\nScheduling algorithms\n");
    printf("1. FCFS\n");
    printf("2. SJF\n");
    printf("3. Round Robin\n");
    printf("4. Priority\n");
    printf("5. Adaptive Round Robin extension\n");
    printf("6. Compare all\n");
    choice = read_int("Select: ", 1, 6);

    switch (choice) {
    case 1:
        result = schedule_fcfs(processes, n);
        print_result("FCFS", &result);
        break;
    case 2:
        result = schedule_sjf(processes, n);
        print_result("SJF", &result);
        break;
    case 3: {
        int q = read_int("Time quantum: ", 1, 100000);
        result = schedule_rr(processes, n, q);
        print_result("Round Robin", &result);
        break;
    }
    case 4:
        result = schedule_priority(processes, n);
        print_result("Priority", &result);
        break;
    case 5: {
        int min_q = read_int("Minimum quantum: ", 1, 100000);
        int max_q = read_int("Maximum quantum: ", min_q, 100000);
        result = schedule_arr(processes, n, min_q, max_q);
        print_result("Adaptive Round Robin", &result);
        break;
    }
    case 6:
        compare_algorithms(processes, n);
        break;
    default:
        break;
    }

    wait_for_enter();
}

void run_scheduler_module(void)
{
    for (;;) {
        int choice;
        Process processes[MAX_PROCESSES];
        int n;

        printf("\n================ Processor Scheduling ================\n");
        printf("1. Use demo data and compare algorithms\n");
        printf("2. Input processes manually\n");
        printf("0. Back\n");
        choice = read_int("Select: ", 0, 2);

        if (choice == 0) {
            return;
        }
        if (choice == 1) {
            n = load_demo_processes(processes);
            compare_algorithms(processes, n);
            wait_for_enter();
        } else {
            n = input_processes(processes);
            run_one_algorithm(processes, n);
        }
    }
}
