#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>

// ---------- 动态分区 ----------
typedef struct Block {
    int start;
    int size;
    int is_free;
    int job_id;
    struct Block *next;
} Block;

Block *head = NULL;
int mem_size;

void init_mem() {
    head = (Block*)malloc(sizeof(Block));
    head->start = 0;
    head->size = mem_size;
    head->is_free = 1;
    head->job_id = -1;
    head->next = NULL;
}

void show_mem() {
    Block *p = head;
    printf("\n当前内存分区链:\n");
    while (p) {
        printf("[%4d-%4d] %s", p->start, p->start + p->size - 1,
               p->is_free ? "空闲" : "已分配");
        if (!p->is_free) printf(" 作业%d", p->job_id);
        printf(" (%dKB)\n", p->size);
        p = p->next;
    }
}

bool allocate_FF(int job, int request) {
    Block *p = head;
    while (p) {
        if (p->is_free && p->size >= request) {
            if (p->size == request) {
                p->is_free = 0;
                p->job_id = job;
            } else {
                Block *new_block = (Block*)malloc(sizeof(Block));
                new_block->start = p->start + request;
                new_block->size = p->size - request;
                new_block->is_free = 1;
                new_block->job_id = -1;
                new_block->next = p->next;
                p->size = request;
                p->is_free = 0;
                p->job_id = job;
                p->next = new_block;
            }
            return true;
        }
        p = p->next;
    }
    return false;
}

bool allocate_BF(int job, int request) {
    Block *best = NULL, *p = head;
    while (p) {
        if (p->is_free && p->size >= request) {
            if (!best || p->size < best->size) best = p;
        }
        p = p->next;
    }
    if (!best) return false;
    if (best->size == request) {
        best->is_free = 0;
        best->job_id = job;
    } else {
        Block *new_block = (Block*)malloc(sizeof(Block));
        new_block->start = best->start + request;
        new_block->size = best->size - request;
        new_block->is_free = 1;
        new_block->job_id = -1;
        new_block->next = best->next;
        best->size = request;
        best->is_free = 0;
        best->job_id = job;
        best->next = new_block;
    }
    return true;
}

void deallocate(int job) {
    Block *p = head;
    bool found = false;
    while (p) {
        if (!p->is_free && p->job_id == job) {
            p->is_free = 1;
            p->job_id = -1;
            found = true;
        }
        p = p->next;
    }
    if (!found) {
        printf("未找到作业%d\n", job);
        return;
    }
    // 合并相邻空闲块
    p = head;
    while (p && p->next) {
        if (p->is_free && p->next->is_free) {
            p->size += p->next->size;
            Block *temp = p->next;
            p->next = temp->next;
            free(temp);
        } else {
            p = p->next;
        }
    }
}

void partition_menu() {
    printf("请输入总内存大小(KB): ");
    scanf("%d", &mem_size);
    init_mem();
    int choice, algo = 1; // 1=FF, 2=BF
    printf("选择算法 (1:首次适应FF, 2:最佳适应BF): ");
    scanf("%d", &algo);
    do {
        printf("\n1.申请内存  2.释放内存  3.显示  0.退出\n选择: ");
        scanf("%d", &choice);
        if (choice == 1) {
            int job, req;
            printf("作业号 大小: ");
            scanf("%d %d", &job, &req);
            bool ok = (algo == 1) ? allocate_FF(job, req) : allocate_BF(job, req);
            printf(ok ? "分配成功\n" : "分配失败\n");
            show_mem();
        } else if (choice == 2) {
            int job;
            printf("释放作业号: ");
            scanf("%d", &job);
            deallocate(job);
            show_mem();
        } else if (choice == 3) show_mem();
    } while (choice != 0);
    // 清理链表
    while (head) { Block *t = head; head = head->next; free(t); }
}

// ---------- 页面置换 ----------
void page_replace() {
    int n, frames_count;
    printf("页面引用串长度: "); scanf("%d", &n);
    int *ref = (int*)malloc(n * sizeof(int));
    printf("依次输入页面号: ");
    for (int i = 0; i < n; i++) scanf("%d", &ref[i]);
    printf("物理块数: "); scanf("%d", &frames_count);
    int *frames = (int*)malloc(frames_count * sizeof(int));
    for (int i = 0; i < frames_count; i++) frames[i] = -1;

    // FIFO
    int fifo_miss = 0, fifo_ptr = 0;
    printf("\n--- FIFO ---\n");
    for (int i = 0; i < frames_count; i++) frames[i] = -1;
    for (int i = 0; i < n; i++) {
        bool hit = false;
        for (int j = 0; j < frames_count; j++)
            if (frames[j] == ref[i]) { hit = true; break; }
        if (!hit) {
            frames[fifo_ptr] = ref[i];
            fifo_ptr = (fifo_ptr + 1) % frames_count;
            fifo_miss++;
            printf("访问%2d: 缺页 -> 块: ", ref[i]);
        } else printf("访问%2d: 命中 -> 块: ", ref[i]);
        for (int j = 0; j < frames_count; j++) printf("%d ", frames[j]);
        printf("\n");
    }
    printf("缺页次数: %d, 缺页率: %.2f%%\n", fifo_miss, 100.0 * fifo_miss / n);

    // LRU
    int lru_miss = 0;
    int *last_used = (int*)malloc(frames_count * sizeof(int));
    for (int i = 0; i < frames_count; i++) { frames[i] = -1; last_used[i] = 0; }
    printf("\n--- LRU ---\n");
    for (int i = 0; i < n; i++) {
        bool hit = false;
        for (int j = 0; j < frames_count; j++) {
            if (frames[j] == ref[i]) {
                hit = true;
                last_used[j] = i;
                break;
            }
        }
        if (!hit) {
            int lru_idx = 0;
            if (frames[0] == -1) {
                lru_idx = 0;
            } else {
                int min_time = last_used[0];
                lru_idx = 0;
                for (int j = 1; j < frames_count; j++) {
                    if (frames[j] == -1) { lru_idx = j; break; }
                    if (last_used[j] < min_time) { min_time = last_used[j]; lru_idx = j; }
                }
            }
            frames[lru_idx] = ref[i];
            last_used[lru_idx] = i;
            lru_miss++;
            printf("访问%2d: 缺页 -> 块: ", ref[i]);
        } else printf("访问%2d: 命中 -> 块: ", ref[i]);
        for (int j = 0; j < frames_count; j++) printf("%d ", frames[j]);
        printf("\n");
    }
    printf("缺页次数: %d, 缺页率: %.2f%%\n", lru_miss, 100.0 * lru_miss / n);

    free(ref); free(frames); free(last_used);
}

int main() {
    int main_choice;
    do {
        printf("\n======== 内存管理模拟 ========\n");
        printf("1.动态分区管理(FF/BF)\n2.页面置换(FIFO/LRU)\n0.退出\n选择: ");
        scanf("%d", &main_choice);
        switch (main_choice) {
            case 1: partition_menu(); break;
            case 2: page_replace(); break;
        }
    } while (main_choice != 0);
    return 0;
}
