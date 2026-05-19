#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>

#define MAX_PROC 100

typedef struct {
    int pid;
    int arrival;
    int burst;
    int priority;        // 小值高优先级
    int remaining;
    int finish;
    int turnaround;
    float weighted_tt;
} Process;

int n;
Process original[MAX_PROC];
Process p[MAX_PROC];

void input() {
    printf("请输入进程数量: ");
    scanf("%d", &n);
    printf("依次输入每个进程的 到达时间 服务时间 优先级(可选，如不需要输入0):\n");
    for (int i = 0; i < n; i++) {
        original[i].pid = i + 1;
        scanf("%d %d %d", &original[i].arrival, &original[i].burst, &original[i].priority);
        original[i].remaining = original[i].burst;
    }
}

void reset() {
    memcpy(p, original, sizeof(Process) * n);
}

int cmp_arrival(const void *a, const void *b) {
    return ((Process*)a)->arrival - ((Process*)b)->arrival;
}

// 每个算法返回平均周转时间和平均带权周转时间（通过指针）
void FCFS(float *avg_tt, float *avg_wtt) {
    reset();
    qsort(p, n, sizeof(Process), cmp_arrival);
    int time = 0;
    printf("\n【FCFS 调度】\n");
    for (int i = 0; i < n; i++) {
        if (time < p[i].arrival) time = p[i].arrival;
        printf("P%d(%d-%d) -> ", p[i].pid, time, time + p[i].burst);
        time += p[i].burst;
        p[i].finish = time;
    }
    printf("End\n");

    *avg_tt = 0; *avg_wtt = 0;
    for (int i = 0; i < n; i++) {
        p[i].turnaround = p[i].finish - p[i].arrival;
        p[i].weighted_tt = (float)p[i].turnaround / p[i].burst;
        *avg_tt += p[i].turnaround;
        *avg_wtt += p[i].weighted_tt;
    }
    *avg_tt /= n;
    *avg_wtt /= n;
    printf("平均周转时间 = %.2f, 平均带权周转时间 = %.2f\n", *avg_tt, *avg_wtt);
}

void SJF(float *avg_tt, float *avg_wtt) { // 非抢占
    reset();
    qsort(p, n, sizeof(Process), cmp_arrival);
    int done = 0, time = 0;
    bool finished[MAX_PROC] = {false};
    printf("\n【SJF 调度】\n");
    while (done < n) {
        int idx = -1, min_burst = 1e9;
        for (int i = 0; i < n; i++) {
            if (!finished[i] && p[i].arrival <= time && p[i].burst < min_burst) {
                min_burst = p[i].burst;
                idx = i;
            }
        }
        if (idx == -1) { time++; continue; }
        printf("P%d(%d-%d) -> ", p[idx].pid, time, time + p[idx].burst);
        time += p[idx].burst;
        p[idx].finish = time;
        finished[idx] = true;
        done++;
    }
    printf("End\n");

    *avg_tt = 0; *avg_wtt = 0;
    for (int i = 0; i < n; i++) {
        p[i].turnaround = p[i].finish - p[i].arrival;
        p[i].weighted_tt = (float)p[i].turnaround / p[i].burst;
        *avg_tt += p[i].turnaround;
        *avg_wtt += p[i].weighted_tt;
    }
    *avg_tt /= n;
    *avg_wtt /= n;
    printf("平均周转时间 = %.2f, 平均带权周转时间 = %.2f\n", *avg_tt, *avg_wtt);
}

void RR(float *avg_tt, float *avg_wtt) {
    reset();
    int quantum;
    printf("请输入时间片大小: ");
    scanf("%d", &quantum);
    qsort(p, n, sizeof(Process), cmp_arrival);
    int queue[MAX_PROC], front = 0, rear = 0;
    bool in_queue[MAX_PROC] = {false};
    int time = 0, done = 0, next = 0;
    while (next < n && p[next].arrival <= time) {
        queue[rear++] = next;
        in_queue[next] = true;
        next++;
    }
    printf("\n【RR 调度】 quantum=%d\n", quantum);
    while (done < n) {
        if (front == rear) {
            if (next < n) time = p[next].arrival;
            while (next < n && p[next].arrival <= time) {
                queue[rear++] = next;
                in_queue[next] = true;
                next++;
            }
            continue;
        }
        int i = queue[front];
        front = (front + 1) % MAX_PROC;
        in_queue[i] = false;
        int exec = p[i].remaining < quantum ? p[i].remaining : quantum;
        printf("P%d(%d-%d) -> ", p[i].pid, time, time + exec);
        time += exec;
        p[i].remaining -= exec;
        while (next < n && p[next].arrival <= time) {
            queue[rear] = next;
            rear = (rear + 1) % MAX_PROC;
            in_queue[next] = true;
            next++;
        }
        if (p[i].remaining > 0) {
            queue[rear] = i;
            rear = (rear + 1) % MAX_PROC;
            in_queue[i] = true;
        } else {
            p[i].finish = time;
            done++;
        }
    }
    printf("End\n");

    *avg_tt = 0; *avg_wtt = 0;
    for (int i = 0; i < n; i++) {
        p[i].turnaround = p[i].finish - p[i].arrival;
        p[i].weighted_tt = (float)p[i].turnaround / p[i].burst;
        *avg_tt += p[i].turnaround;
        *avg_wtt += p[i].weighted_tt;
    }
    *avg_tt /= n;
    *avg_wtt /= n;
    printf("平均周转时间 = %.2f, 平均带权周转时间 = %.2f\n", *avg_tt, *avg_wtt);
}

void Priority(float *avg_tt, float *avg_wtt) { // 非抢占
    reset();
    qsort(p, n, sizeof(Process), cmp_arrival);
    int done = 0, time = 0;
    bool finished[MAX_PROC] = {false};
    printf("\n【优先级调度】\n");
    while (done < n) {
        int idx = -1, min_prio = 1e9;
        for (int i = 0; i < n; i++) {
            if (!finished[i] && p[i].arrival <= time && p[i].priority < min_prio) {
                min_prio = p[i].priority;
                idx = i;
            }
        }
        if (idx == -1) { time++; continue; }
        printf("P%d(prio=%d)(%d-%d) -> ", p[idx].pid, p[idx].priority, time, time + p[idx].burst);
        time += p[idx].burst;
        p[idx].finish = time;
        finished[idx] = true;
        done++;
    }
    printf("End\n");

    *avg_tt = 0; *avg_wtt = 0;
    for (int i = 0; i < n; i++) {
        p[i].turnaround = p[i].finish - p[i].arrival;
        p[i].weighted_tt = (float)p[i].turnaround / p[i].burst;
        *avg_tt += p[i].turnaround;
        *avg_wtt += p[i].weighted_tt;
    }
    *avg_tt /= n;
    *avg_wtt /= n;
    printf("平均周转时间 = %.2f, 平均带权周转时间 = %.2f\n", *avg_tt, *avg_wtt);
}

// 新增：性能对比分析函数
void performance_analysis(float tt[], float wtt[], char *names[]) {
    printf("\n\n========== 调度算法性能对比分析 ==========\n");
    
    // 构造数组用于排序而不改变原顺序
    int indices[4] = {0, 1, 2, 3};
    
    // 按平均周转时间排序（冒泡，值越小越好）
    for (int i = 0; i < 4; i++) {
        for (int j = i + 1; j < 4; j++) {
            if (tt[indices[i]] > tt[indices[j]]) {
                int tmp = indices[i];
                indices[i] = indices[j];
                indices[j] = tmp;
            }
        }
    }
    printf("\n► 按平均周转时间排序（短 → 长）：\n");
    printf("%-12s %-15s %-15s\n", "排名", "算法", "平均周转时间");
    for (int i = 0; i < 4; i++) {
        printf("%-12d %-15s %.2f\n", i+1, names[indices[i]], tt[indices[i]]);
    }

    // 按平均带权周转时间排序
    for (int i = 0; i < 4; i++) {
        for (int j = i + 1; j < 4; j++) {
            if (wtt[indices[i]] > wtt[indices[j]]) {
                int tmp = indices[i];
                indices[i] = indices[j];
                indices[j] = tmp;
            }
        }
    }
    printf("\n► 按平均带权周转时间排序（低 → 高）：\n");
    printf("%-12s %-15s %-15s\n", "排名", "算法", "平均带权周转时间");
    for (int i = 0; i < 4; i++) {
        printf("%-12d %-15s %.2f\n", i+1, names[indices[i]], wtt[indices[i]]);
    }

    // 自动总结
    printf("\n► 算法特点总结：\n");
    printf("1. FCFS（先来先服务）：实现简单，对长作业有利，短作业可能长时间等待；有利于CPU繁忙型作业，不适合交互式系统。\n");
    printf("2. SJF（短作业优先）：平均等待时间和平均周转时间通常最优，但需要预知执行时间，长作业可能饥饿；非抢占式。\n");
    printf("3. RR（时间片轮转）：公平性好，响应时间快，适合分时交互系统；性能依赖时间片大小，过短增加上下文切换开销，过长退化为FCFS。\n");
    printf("4. 优先级调度：灵活性高，可满足不同作业的紧迫程度；静态优先级可能导致低优先级饥饿，可采用老化技术解决。\n");

    // 根据数据做简单判断
    if (tt[1] <= tt[0] && tt[1] <= tt[2] && tt[1] <= tt[3])
        printf("→ 本次测试中，SJF 的周转时间最优，符合其最短平均等待的理论特性。\n");
    if (tt[0] > tt[2] && tt[0] > tt[3])
        printf("→ FCFS 周转时间较长，印证了“护航效应”（长作业导致后续短作业长时间等待）。\n");
    printf("==========================================\n\n");
}

int main() {
    input();
    
    float tt[4], wtt[4];
    char *names[4] = {"FCFS", "SJF", "RR", "优先级"};
    
    FCFS(&tt[0], &wtt[0]);
    SJF(&tt[1], &wtt[1]);
    RR(&tt[2], &wtt[2]);
    Priority(&tt[3], &wtt[3]);
    
    performance_analysis(tt, wtt, names);
    
    return 0;
}
