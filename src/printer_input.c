#include "printer_input.h"

int parse_rgb_value(const char *text, int *value) {
    int parsed = 0;
    const char *cursor = text;

    if (text == 0 || value == 0 || *text == '\0') return 0;

    while (*cursor != '\0') {
        if (*cursor < '0' || *cursor > '9') return 0;
        parsed = parsed * 10 + (*cursor - '0');
        if (parsed > 255) return 0;
        cursor++;
    }

    *value = parsed;
    return 1;
}
