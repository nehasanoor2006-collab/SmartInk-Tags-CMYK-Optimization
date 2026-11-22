/**
 * SmartInk Tags - CMY/CMYK Ink Optimization
 * File: color_conversion.c
 * Description: Implementation of RGB and CMYK color conversions.
 */

#include "color_conversion.h"
#include <math.h>

float clamp01(float val) {
    if (val < 0.0f) return 0.0f;
    if (val > 1.0f) return 1.0f;
    return val;
}

float min3(float a, float b, float c) {
    float m = a;
    if (b < m) m = b;
    if (c < m) m = c;
    return m;
}

float max3(float a, float b, float c) {
    float m = a;
    if (b > m) m = b;
    if (c > m) m = c;
    return m;
}

RGBColor make_rgb_from_255(int r, int g, int b) {
    RGBColor color;
    color.r = clamp01((float)r / 255.0f);
    color.g = clamp01((float)g / 255.0f);
    color.b = clamp01((float)b / 255.0f);
    return color;
}

RGBColor make_rgb_normalized(float r, float g, float b) {
    RGBColor color;
    color.r = clamp01(r);
    color.g = clamp01(g);
    color.b = clamp01(b);
    return color;
}

void rgb_to_cmy(RGBColor rgb, float *c, float *m, float *y) {
    if (c) *c = clamp01(1.0f - rgb.r);
    if (m) *m = clamp01(1.0f - rgb.g);
    if (y) *y = clamp01(1.0f - rgb.b);
}

CMYKColor rgb_to_standard_cmyk(RGBColor rgb) {
    CMYKColor out;
    float c, m, y;
    rgb_to_cmy(rgb, &c, &m, &y);

    float k = min3(c, m, y);
    if (k >= 0.9999f) {
        /* Pure black condition */
        out.c = 0.0f;
        out.m = 0.0f;
        out.y = 0.0f;
        out.k = 1.0f;
        return out;
    }

    /* Standard normalized subtractive removal */
    out.c = clamp01((c - k) / (1.0f - k));
    out.m = clamp01((m - k) / (1.0f - k));
    out.y = clamp01((y - k) / (1.0f - k));
    out.k = clamp01(k);
    return out;
}
