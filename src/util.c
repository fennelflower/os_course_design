#include "os_design.h"

#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int read_int(const char *prompt, int min_value, int max_value)
{
    char line[MAX_LINE];

    for (;;) {
        char *end = NULL;
        long value;

        printf("%s", prompt);
        if (fgets(line, sizeof(line), stdin) == NULL) {
            clearerr(stdin);
            continue;
        }

        value = strtol(line, &end, 10);
        while (end != NULL && isspace((unsigned char)*end)) {
            end++;
        }

        if (end == line || (end != NULL && *end != '\0')) {
            printf("Invalid integer, please retry.\n");
            continue;
        }
        if (value < min_value || value > max_value) {
            printf("Value must be in [%d, %d].\n", min_value, max_value);
            continue;
        }

        return (int)value;
    }
}

void read_line(const char *prompt, char *buffer, size_t size)
{
    size_t len;

    if (size == 0) {
        return;
    }

    printf("%s", prompt);
    if (fgets(buffer, (int)size, stdin) == NULL) {
        clearerr(stdin);
        buffer[0] = '\0';
        return;
    }

    len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') {
        buffer[len - 1] = '\0';
    }
}

void wait_for_enter(void)
{
    char line[MAX_LINE];

    printf("\nPress Enter to continue...");
    (void)fgets(line, sizeof(line), stdin);
}
