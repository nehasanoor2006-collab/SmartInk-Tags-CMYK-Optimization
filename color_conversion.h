/**
 * SmartInk Tags - CMY/CMYK Ink Optimization
 * File: color_conversion.h
 * Description: Data structures and prototypes for RGB and CMYK color conversions.
 */

#ifndef COLOR_CONVERSION_H
#define COLOR_CONVERSION_H

/* Structure to represent an RGB color */
typedef struct {
    float r; /* Red component [0.0, 1.0] */
    float g; /* Green component [0.0, 1.0] */
    float b; /* Blue component [0.0, 1.0] */
} RGBColor;

/* Structure to represent a CMYK color */
typedef struct {
    float c; /* Cyan component [0.0, 1.0] */
    float m; /* Magenta component [0.0, 1.0] */
    float y; /* Yellow component [0.0, 1.0] */
    float k; /* Key / Black component [0.0, 1.0] */
} CMYKColor;

/* Utility to clamp a floating-point value to [0.0, 1.0] */
float clamp01(float val);

/* Utility to find the minimum of three floats */
float min3(float a, float b, float c);

/* Utility to find the maximum of three floats */
float max3(float a, float b, float c);

/* Construct an RGBColor from integer values in range [0, 255] */
RGBColor make_rgb_from_255(int r, int g, int b);

/* Construct an RGBColor from normalized float values [0.0, 1.0] */
RGBColor make_rgb_normalized(float r, float g, float b);

/* Convert RGB to raw CMY (Cyan = 1-R, Magenta = 1-G, Yellow = 1-B) */
void rgb_to_cmy(RGBColor rgb, float *c, float *m, float *y);

/* Convert RGB to standard CMYK with full black generation */
CMYKColor rgb_to_standard_cmyk(RGBColor rgb);

#endif /* COLOR_CONVERSION_H */
