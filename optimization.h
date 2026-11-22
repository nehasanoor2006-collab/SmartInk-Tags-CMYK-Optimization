/**
 * SmartInk Tags - CMY/CMYK Ink Optimization
 * File: optimization.h
 * Description: Data structures and calculation functions for Baseline, UCR,
 *              GCR, and Optimized CMYK ink methods.
 */

#ifndef OPTIMIZATION_H
#define OPTIMIZATION_H

#include "color_conversion.h"

/* Preset Tag Indices */
#define PRESET_TAG_LIGHT_BLUE   0
#define PRESET_TAG_MEDIUM_BLUE  1
#define PRESET_TAG_DARK_BLUE    2
#define PRESET_TAG_CUSTOM      -1

/* Result structure for a single ink method */
typedef struct {
    char methodName[32];
    CMYKColor cmyk;
    float totalInk;
    float inkSavedPercent; /* Compared against Baseline */
} InkMethodResult;

/* Summary structure holding results for all four methods */
typedef struct {
    RGBColor rgb;
    int presetTagIndex; /* 0, 1, 2, or -1 */
    char tagName[48];
    int discountPercent;

    InkMethodResult baseline;
    InkMethodResult ucr;
    InkMethodResult gcr;
    InkMethodResult optimized;
} OptimizationSummary;

/* Calculate the complete optimization comparison for the current RGB and preset tag */
OptimizationSummary calculate_ink_optimization(RGBColor rgb, int presetTagIndex);

/* Helper functions for individual methods */
InkMethodResult calc_baseline_method(RGBColor rgb, int presetTagIndex);
InkMethodResult calc_ucr_method(RGBColor rgb, int presetTagIndex, float baselineTotal);
InkMethodResult calc_gcr_method(RGBColor rgb, int presetTagIndex, float baselineTotal);
InkMethodResult calc_optimized_method(RGBColor rgb, int presetTagIndex, float baselineTotal);

#endif /* OPTIMIZATION_H */
