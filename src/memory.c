#include "os_design.h"

#include <stdio.h>
#include <string.h>

#define MAX_BLOCKS 64
#define MAX_REFERENCES 128
#define PAGE_EMPTY (-1)

typedef struct {
    int start;
    int size;
    int pid;
    int free;
} MemBlock;

static void print_blocks(const MemBlock blocks[], int count)
{
    int i;

    printf("\nMemory blocks:\n");
    printf("%-6s %-8s %-8s %-8s\n", "Index", "Start", "Size", "State");
    for (i = 0; i < count; i++) {
        if (blocks[i].free) {
            printf("%-6d %-8d %-8d FREE\n", i, blocks[i].start, blocks[i].size);
        } else {
            printf("%-6d %-8d %-8d P%d\n", i, blocks[i].start, blocks[i].size, blocks[i].pid);
        }
    }
}

static void init_partition(MemBlock blocks[], int *count, int total_size)
{
    *count = 1;
    blocks[0].start = 0;
    blocks[0].size = total_size;
    blocks[0].pid = 0;
    blocks[0].free = 1;
}

static void merge_free_blocks(MemBlock blocks[], int *count)
{
    int i = 0;

    while (i < *count - 1) {
        if (blocks[i].free && blocks[i + 1].free) {
            int j;
            blocks[i].size += blocks[i + 1].size;
            for (j = i + 1; j < *count - 1; j++) {
                blocks[j] = blocks[j + 1];
            }
            (*count)--;
        } else {
            i++;
        }
    }
}

static int allocate_partition(MemBlock blocks[], int *count, int pid, int size, int best_fit)
{
    int i;
    int chosen = -1;

    for (i = 0; i < *count; i++) {
        if (blocks[i].free && blocks[i].size >= size) {
            if (!best_fit) {
                chosen = i;
                break;
            }
            if (chosen == -1 || blocks[i].size < blocks[chosen].size) {
                chosen = i;
            }
        }
    }

    if (chosen == -1) {
        printf("Allocation failed: no block is large enough.\n");
        return 0;
    }

    if (blocks[chosen].size == size) {
        blocks[chosen].pid = pid;
        blocks[chosen].free = 0;
    } else {
        int j;
        if (*count >= MAX_BLOCKS) {
            printf("Allocation failed: block table is full.\n");
            return 0;
        }
        for (j = *count; j > chosen + 1; j--) {
            blocks[j] = blocks[j - 1];
        }
        blocks[chosen + 1].start = blocks[chosen].start + size;
        blocks[chosen + 1].size = blocks[chosen].size - size;
        blocks[chosen + 1].pid = 0;
        blocks[chosen + 1].free = 1;
        blocks[chosen].size = size;
        blocks[chosen].pid = pid;
        blocks[chosen].free = 0;
        (*count)++;
    }

    printf("Allocated P%d, size %d.\n", pid, size);
    return 1;
}

static int free_partition(MemBlock blocks[], int *count, int pid)
{
    int i;

    for (i = 0; i < *count; i++) {
        if (!blocks[i].free && blocks[i].pid == pid) {
            blocks[i].pid = 0;
            blocks[i].free = 1;
            merge_free_blocks(blocks, count);
            printf("Freed P%d.\n", pid);
            return 1;
        }
    }

    printf("Free failed: P%d not found.\n", pid);
    return 0;
}

static void run_partition_demo(int best_fit)
{
    MemBlock blocks[MAX_BLOCKS];
    int count;

    printf("\nDynamic partition demo: %s\n", best_fit ? "Best Fit" : "First Fit");
    init_partition(blocks, &count, 128);
    print_blocks(blocks, count);

    (void)allocate_partition(blocks, &count, 1, 20, best_fit);
    print_blocks(blocks, count);
    (void)allocate_partition(blocks, &count, 2, 35, best_fit);
    print_blocks(blocks, count);
    (void)allocate_partition(blocks, &count, 3, 18, best_fit);
    print_blocks(blocks, count);
    (void)free_partition(blocks, &count, 2);
    print_blocks(blocks, count);
    (void)allocate_partition(blocks, &count, 4, 30, best_fit);
    print_blocks(blocks, count);
    (void)allocate_partition(blocks, &count, 5, 12, best_fit);
    print_blocks(blocks, count);
    (void)free_partition(blocks, &count, 1);
    print_blocks(blocks, count);
    (void)allocate_partition(blocks, &count, 6, 10, best_fit);
    print_blocks(blocks, count);
}

static void run_partition_custom(void)
{
    MemBlock blocks[MAX_BLOCKS];
    int count;
    int total_size = read_int("Total memory size: ", 1, 1000000);
    int best_fit = read_int("Algorithm (1=First Fit, 2=Best Fit): ", 1, 2) == 2;

    init_partition(blocks, &count, total_size);

    for (;;) {
        int choice;

        printf("\nDynamic partition menu\n");
        printf("1. Allocate\n");
        printf("2. Free\n");
        printf("3. Show blocks\n");
        printf("0. Back\n");
        choice = read_int("Select: ", 0, 3);

        if (choice == 0) {
            return;
        }
        if (choice == 1) {
            int pid = read_int("Process id: ", 1, 1000000);
            int size = read_int("Request size: ", 1, total_size);
            (void)allocate_partition(blocks, &count, pid, size, best_fit);
        } else if (choice == 2) {
            int pid = read_int("Process id to free: ", 1, 1000000);
            (void)free_partition(blocks, &count, pid);
        } else {
            print_blocks(blocks, count);
        }
    }
}

static int page_hit(const int frames[], int frame_count, int page)
{
    int i;

    for (i = 0; i < frame_count; i++) {
        if (frames[i] == page) {
            return i;
        }
    }
    return -1;
}

static void print_frames(const int frames[], int frame_count)
{
    int i;

    printf("Frames: ");
    for (i = 0; i < frame_count; i++) {
        if (frames[i] == PAGE_EMPTY) {
            printf("[ ] ");
        } else {
            printf("[%d] ", frames[i]);
        }
    }
    printf("\n");
}

static void run_fifo_pages(const int references[], int ref_count, int frame_count)
{
    int frames[MAX_REFERENCES];
    int next = 0;
    int faults = 0;
    int i;

    for (i = 0; i < frame_count; i++) {
        frames[i] = PAGE_EMPTY;
    }

    printf("\nFIFO page replacement\n");
    for (i = 0; i < ref_count; i++) {
        int page = references[i];
        int hit = page_hit(frames, frame_count, page) >= 0;

        if (!hit) {
            frames[next] = page;
            next = (next + 1) % frame_count;
            faults++;
        }

        printf("Ref %-4d %s  ", page, hit ? "hit " : "fault");
        print_frames(frames, frame_count);
    }

    printf("Page faults: %d, fault rate: %.2f%%\n", faults, (double)faults * 100.0 / ref_count);
}

static void run_lru_pages(const int references[], int ref_count, int frame_count)
{
    int frames[MAX_REFERENCES];
    int last_used[MAX_REFERENCES];
    int faults = 0;
    int i;

    for (i = 0; i < frame_count; i++) {
        frames[i] = PAGE_EMPTY;
        last_used[i] = -1;
    }

    printf("\nLRU page replacement\n");
    for (i = 0; i < ref_count; i++) {
        int page = references[i];
        int pos = page_hit(frames, frame_count, page);
        int hit = pos >= 0;

        if (hit) {
            last_used[pos] = i;
        } else {
            int replace = -1;
            int j;

            faults++;
            for (j = 0; j < frame_count; j++) {
                if (frames[j] == PAGE_EMPTY) {
                    replace = j;
                    break;
                }
            }
            if (replace == -1) {
                replace = 0;
                for (j = 1; j < frame_count; j++) {
                    if (last_used[j] < last_used[replace]) {
                        replace = j;
                    }
                }
            }
            frames[replace] = page;
            last_used[replace] = i;
        }

        printf("Ref %-4d %s  ", page, hit ? "hit " : "fault");
        print_frames(frames, frame_count);
    }

    printf("Page faults: %d, fault rate: %.2f%%\n", faults, (double)faults * 100.0 / ref_count);
}

static void run_page_demo(void)
{
    const int refs[] = {7, 0, 1, 2, 0, 3, 0, 4, 2, 3, 0, 3, 2};
    int ref_count = (int)(sizeof(refs) / sizeof(refs[0]));
    int frame_count = 3;

    printf("\nPage replacement demo, frame count = %d\n", frame_count);
    run_fifo_pages(refs, ref_count, frame_count);
    run_lru_pages(refs, ref_count, frame_count);
}

static void run_page_custom(void)
{
    int references[MAX_REFERENCES];
    int frame_count = read_int("Frame count: ", 1, MAX_REFERENCES);
    int ref_count = read_int("Reference length: ", 1, MAX_REFERENCES);
    int i;
    int choice;

    for (i = 0; i < ref_count; i++) {
        char prompt[64];
        (void)snprintf(prompt, sizeof(prompt), "Reference %d: ", i + 1);
        references[i] = read_int(prompt, 0, 1000000);
    }

    printf("1. FIFO\n");
    printf("2. LRU\n");
    printf("3. Compare FIFO and LRU\n");
    choice = read_int("Select: ", 1, 3);

    if (choice == 1 || choice == 3) {
        run_fifo_pages(references, ref_count, frame_count);
    }
    if (choice == 2 || choice == 3) {
        run_lru_pages(references, ref_count, frame_count);
    }
}

void run_memory_module(void)
{
    for (;;) {
        int choice;

        printf("\n================ Memory Management ================\n");
        printf("1. Dynamic partition demo: First Fit\n");
        printf("2. Dynamic partition demo: Best Fit\n");
        printf("3. Page replacement demo: FIFO vs LRU\n");
        printf("4. Custom dynamic partition\n");
        printf("5. Custom page replacement\n");
        printf("0. Back\n");
        choice = read_int("Select: ", 0, 5);

        switch (choice) {
        case 0:
            return;
        case 1:
            run_partition_demo(0);
            wait_for_enter();
            break;
        case 2:
            run_partition_demo(1);
            wait_for_enter();
            break;
        case 3:
            run_page_demo();
            wait_for_enter();
            break;
        case 4:
            run_partition_custom();
            break;
        case 5:
            run_page_custom();
            wait_for_enter();
            break;
        default:
            break;
        }
    }
}
