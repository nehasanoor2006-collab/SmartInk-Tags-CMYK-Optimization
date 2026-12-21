#include "printer_input.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    int value = -1;

    assert(parse_rgb_value("0", &value) && value == 0);
    assert(parse_rgb_value("255", &value) && value == 255);
    assert(parse_rgb_value("089", &value) && value == 89);
    assert(!parse_rgb_value("", &value));
    assert(!parse_rgb_value("256", &value));
    assert(!parse_rgb_value("-1", &value));
    assert(!parse_rgb_value("2x", &value));
    assert(!parse_rgb_value("99999999999999999999", &value));
    assert(!parse_rgb_value("12", 0));

    puts("Printer RGB input tests passed.");
    return 0;
}
