#ifndef OS_DESIGN_H
#define OS_DESIGN_H

#include <stddef.h>

#define MAX_PROCESSES 32
#define MAX_SEGMENTS 4096
#define MAX_LINE 512

int read_int(const char *prompt, int min_value, int max_value);
void read_line(const char *prompt, char *buffer, size_t size);
void wait_for_enter(void);

void run_scheduler_module(void);
void run_memory_module(void);
void run_sync_module(void);
void run_filesystem_module(void);

#endif
