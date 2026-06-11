#include "os_design.h"

#include <stdio.h>
#include <stdlib.h>
#include <time.h>

static void print_main_menu(void)
{
    printf("\n================ OS Course Design ================\n");
    printf("1. Processor scheduling\n");
    printf("2. Memory management\n");
    printf("3. Process synchronization\n");
    printf("4. File system\n");
    printf("0. Exit\n");
}

int main(void)
{
    srand((unsigned int)time(NULL));

    for (;;) {
        int choice;

        print_main_menu();
        choice = read_int("Select: ", 0, 4);

        switch (choice) {
        case 1:
            run_scheduler_module();
            break;
        case 2:
            run_memory_module();
            break;
        case 3:
            run_sync_module();
            break;
        case 4:
            run_filesystem_module();
            break;
        case 0:
            printf("Bye.\n");
            return 0;
        default:
            break;
        }
    }
}
