#ifndef UI_H
#define UI_H

#include <stddef.h>

void read_line(const char *prompt, char *buffer, size_t size);
int read_int(const char *prompt, int *out_value);
int read_int_range(const char *prompt, int min_val, int max_val, int *out_value);
int confirm_yes_no(const char *prompt);
void pause_screen(void);

#endif
