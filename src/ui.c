#include "ui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <ctype.h>

void read_line(const char *prompt, char *buffer, size_t size) {
    if (prompt) {
        printf("%s", prompt);
        fflush(stdout);
    }
    if (!fgets(buffer, (int)size, stdin)) {
        buffer[0] = '\0';
        return;
    }
    size_t len = strlen(buffer);
    if (len > 0 && buffer[len - 1] == '\n') {
        buffer[--len] = '\0';
        if (len > 0 && buffer[len - 1] == '\r') buffer[--len] = '\0';
    } else {
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF) {}
    }
}

int read_int(const char *prompt, int *out_value) {
    char buf[64];
    read_line(prompt, buf, sizeof(buf));
    if (buf[0] == '\0') return 0;

    char *endptr = NULL;
    errno = 0;
    long val = strtol(buf, &endptr, 10);
    if (errno != 0 || endptr == buf) return 0;
    while (*endptr && isspace((unsigned char)*endptr)) endptr++;
    if (*endptr != '\0') return 0;

    *out_value = (int)val;
    return 1;
}

int read_int_range(const char *prompt, int min_val, int max_val, int *out_value) {
    int val = 0;
    if (!read_int(prompt, &val)) return 0;
    if (val < min_val || val > max_val) return 0;
    *out_value = val;
    return 1;
}

int confirm_yes_no(const char *prompt) {
    char buf[16];
    read_line(prompt, buf, sizeof(buf));
    return (buf[0] == 'Y' || buf[0] == 'y');
}

void pause_screen(void) {
    char dummy[8];
    read_line("\nNhan Enter de quay lai menu...", dummy, sizeof(dummy));
}
