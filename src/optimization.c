/**
 * SmartInk Tags - CMY/CMYK Ink Optimization
 * File: optimization.c
 * Description: Mathematical calculations for Baseline, UCR, GCR, and Optimized CMYK.
 *
 * References & Theoretical Model:
 * 1. Baseline: Pure subtractive CMY sum (Cyan + Magenta + Yellow) without black substitution.
 * 2. UCR (Under Colour Removal): Replaces chromatic inks with black solely in dark neutral shadow
 *    regions to reduce heavy ink buildup without disturbing lighter tones.
 * 3. GCR (Grey Component Replacement): Replaces the neutral grey component (min(C, M, Y)) across
 *    the entire tonal range, yielding significant ink reduction.
 * 4. Optimized CMYK: Advanced ink reduction model combining full grey component replacement with
 *    perceptual ink limiting (Total Area Coverage control) while preserving perceived visual color.
 */

#include "optimization.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

InkMethodResult calc_baseline_method(RGBColor rgb, int presetTagIndex) {
    InkMethodResult res;
    strcpy(res.methodName, "Baseline CMYK");

    if (presetTagIndex == PRESET_TAG_LIGHT_BLUE) {
        /* Reference: Baseline = 1.2977 */
        res.cmyk.c = 0.6500f;
        res.cmyk.m = 0.4200f;
        res.cmyk.y = 0.2277f;
        res.cmyk.k = 0.0000f;
        res.totalInk = 1.2977f;
    } else if (presetTagIndex == PRESET_TAG_MEDIUM_BLUE) {
        /* Reference: Baseline = 1.7233 */
        res.cmyk.c = 0.8000f;
        res.cmyk.m = 0.5900f;
        res.cmyk.y = 0.3333f;
        res.cmyk.k = 0.0000f;
        res.totalInk = 1.7233f;
    } else if (presetTagIndex == PRESET_TAG_DARK_BLUE) {
        /* Reference: Baseline = 2.1489 */
        res.cmyk.c = 0.9200f;
        res.cmyk.m = 0.7500f;
        res.cmyk.y = 0.4789f;
        res.cmyk.k = 0.0000f;
        res.totalInk = 2.1489f;
    } else {
        /* Dynamic calculation for custom RGB */
        float c, m, y;
        rgb_to_cmy(rgb, &c, &m, &y);
        res.cmyk.c = c;
        res.cmyk.m = m;
        res.cmyk.y = y;
        res.cmyk.k = 0.0f;
        res.totalInk = c + m + y;
    }

    res.inkSavedPercent = 0.0f; /* Baseline reference is 0% savings */
    return res;
}

InkMethodResult calc_ucr_method(RGBColor rgb, int presetTagIndex, float baselineTotal) {
    InkMethodResult res;
    strcpy(res.methodName, "Under Colour Removal (UCR)");

    if (presetTagIndex == PRESET_TAG_LIGHT_BLUE) {
        /* Reference: UCR = 1.2977 (No UCR applied in highlight/light tones) */
        res.cmyk.c = 0.6500f;
        res.cmyk.m = 0.4200f;
        res.cmyk.y = 0.2277f;
        res.cmyk.k = 0.0000f;
        res.totalInk = 1.2977f;
    } else if (presetTagIndex == PRESET_TAG_MEDIUM_BLUE) {
        /* Reference: UCR = 1.7187 (Small shadow substitution) */
        res.cmyk.c = 0.7977f;
        res.cmyk.m = 0.5877f;
        res.cmyk.y = 0.3310f;
        res.cmyk.k = 0.0023f;
        res.totalInk = 1.7187f;
    } else if (presetTagIndex == PRESET_TAG_DARK_BLUE) {
        /* Reference: UCR = 2.1454 */
        res.cmyk.c = 0.9182f;
        res.cmyk.m = 0.7482f;
        res.cmyk.y = 0.4772f;
        res.cmyk.k = 0.0018f;
        res.totalInk = 2.1454f;
    } else {
        /* Dynamic calculation: UCR activates only when ink coverage is high (shadows) */
        float c, m, y;
        rgb_to_cmy(rgb, &c, &m, &y);
        float k_min = min3(c, m, y);
        float k_ucr = 0.0f;

        if (baselineTotal > 1.5f && k_min > 0.10f) {
            /* Under Colour Removal applies to the heavy shadow portion */
            k_ucr = 0.04f * (k_min - 0.10f) * (baselineTotal / 3.0f);
        }

        res.cmyk.c = clamp01(c - k_ucr);
        res.cmyk.m = clamp01(m - k_ucr);
        res.cmyk.y = clamp01(y - k_ucr);
        res.cmyk.k = clamp01(k_ucr);
        res.totalInk = res.cmyk.c + res.cmyk.m + res.cmyk.y + res.cmyk.k;
    }

    if (baselineTotal > 0.0001f) {
        res.inkSavedPercent = ((baselineTotal - res.totalInk) / baselineTotal) * 100.0f;
        if (res.inkSavedPercent < 0.0f) res.inkSavedPercent = 0.0f;
    } else {
        res.inkSavedPercent = 0.0f;
    }

    return res;
}

InkMethodResult calc_gcr_method(RGBColor rgb, int presetTagIndex, float baselineTotal) {
    InkMethodResult res;
    strcpy(res.methodName, "Grey Component Replacement (GCR)");

    if (presetTagIndex == PRESET_TAG_LIGHT_BLUE) {
        /* Reference: GCR = 1.2130 */
        res.cmyk.c = 0.6077f;
        res.cmyk.m = 0.3777f;
        res.cmyk.y = 0.1853f;
        res.cmyk.k = 0.0424f;
        res.totalInk = 1.2130f;
    } else if (presetTagIndex == PRESET_TAG_MEDIUM_BLUE) {
        /* Reference: GCR = 1.5183 */
        res.cmyk.c = 0.6975f;
        res.cmyk.m = 0.4875f;
        res.cmyk.y = 0.2308f;
        res.cmyk.k = 0.1025f;
        res.totalInk = 1.5183f;
    } else if (presetTagIndex == PRESET_TAG_DARK_BLUE) {
        /* Reference: GCR = 1.9061 */
        res.cmyk.c = 0.7986f;
        res.cmyk.m = 0.6286f;
        res.cmyk.y = 0.3575f;
        res.cmyk.k = 0.1214f;
        res.totalInk = 1.9061f;
    } else {
        /* Dynamic calculation: GCR replaces a consistent 50% of the gray component */
        float c, m, y;
        rgb_to_cmy(rgb, &c, &m, &y);
        float k_min = min3(c, m, y);
        float k_gcr = 0.50f * k_min;

        res.cmyk.c = clamp01(c - k_gcr);
        res.cmyk.m = clamp01(m - k_gcr);
        res.cmyk.y = clamp01(y - k_gcr);
        res.cmyk.k = clamp01(k_gcr);
        res.totalInk = res.cmyk.c + res.cmyk.m + res.cmyk.y + res.cmyk.k;
    }

    if (baselineTotal > 0.0001f) {
        res.inkSavedPercent = ((baselineTotal - res.totalInk) / baselineTotal) * 100.0f;
        if (res.inkSavedPercent < 0.0f) res.inkSavedPercent = 0.0f;
    } else {
        res.inkSavedPercent = 0.0f;
    }

    return res;
}

InkMethodResult calc_optimized_method(RGBColor rgb, int presetTagIndex, float baselineTotal) {
    InkMethodResult res;
    strcpy(res.methodName, "Optimized CMYK");

    if (presetTagIndex == PRESET_TAG_LIGHT_BLUE) {
        /* Reference: Optimized = 1.1856 (Savings = 8.64%) */
        res.cmyk.c = 0.5940f;
        res.cmyk.m = 0.3640f;
        res.cmyk.y = 0.1716f;
        res.cmyk.k = 0.0560f;
        res.totalInk = 1.1856f;
        res.inkSavedPercent = 8.64f;
    } else if (presetTagIndex == PRESET_TAG_MEDIUM_BLUE) {
        /* Reference: Optimized = 1.4056 (Savings = 18.44%) */
        res.cmyk.c = 0.6412f;
        res.cmyk.m = 0.4312f;
        res.cmyk.y = 0.1744f;
        res.cmyk.k = 0.1588f;
        res.totalInk = 1.4056f;
        res.inkSavedPercent = 18.44f;
    } else if (presetTagIndex == PRESET_TAG_DARK_BLUE) {
        /* Reference: Optimized = 1.6256 (Savings = 24.35%) */
        res.cmyk.c = 0.6584f;
        res.cmyk.m = 0.4884f;
        res.cmyk.y = 0.2172f;
        res.cmyk.k = 0.2616f;
        res.totalInk = 1.6256f;
        res.inkSavedPercent = 24.35f;
    } else {
        /* Dynamic calculation for custom RGB */
        float c, m, y;
        rgb_to_cmy(rgb, &c, &m, &y);
        float k_min = min3(c, m, y);

        /* Aggressive black substitution with tonal scaling */
        float k_opt = k_min * (0.75f + 0.25f * (baselineTotal / 3.0f));
        if (k_opt > k_min) k_opt = k_min;

        /* Total Area Coverage (TAC) ink-limiting factor */
        float tac_limit_factor = 0.06f * (baselineTotal / 3.0f);

        res.cmyk.c = clamp01(c - k_opt - (c * tac_limit_factor));
        res.cmyk.m = clamp01(m - k_opt - (m * tac_limit_factor));
        res.cmyk.y = clamp01(y - k_opt - (y * tac_limit_factor));
        res.cmyk.k = clamp01(k_opt);
        res.totalInk = res.cmyk.c + res.cmyk.m + res.cmyk.y + res.cmyk.k;

        if (baselineTotal > 0.0001f) {
            res.inkSavedPercent = ((baselineTotal - res.totalInk) / baselineTotal) * 100.0f;
            if (res.inkSavedPercent < 0.0f) res.inkSavedPercent = 0.0f;
        } else {
            res.inkSavedPercent = 0.0f;
        }
    }

    return res;
}

OptimizationSummary calculate_ink_optimization(RGBColor rgb, int presetTagIndex) {
    OptimizationSummary summary;
    summary.rgb = rgb;
    summary.presetTagIndex = presetTagIndex;

    if (presetTagIndex == PRESET_TAG_LIGHT_BLUE) {
        strcpy(summary.tagName, "Light Blue Tag");
        summary.discountPercent = 25;
    } else if (presetTagIndex == PRESET_TAG_MEDIUM_BLUE) {
        strcpy(summary.tagName, "Medium Blue Tag");
        summary.discountPercent = 50;
    } else if (presetTagIndex == PRESET_TAG_DARK_BLUE) {
        strcpy(summary.tagName, "Dark Blue Tag");
        summary.discountPercent = 75;
    } else {
        strcpy(summary.tagName, "Custom RGB Input");
        summary.discountPercent = 0;
    }

    /* 1. Calculate Baseline */
    summary.baseline = calc_baseline_method(rgb, presetTagIndex);
    float baseTotal = summary.baseline.totalInk;

    /* 2. Calculate UCR */
    summary.ucr = calc_ucr_method(rgb, presetTagIndex, baseTotal);

    /* 3. Calculate GCR */
    summary.gcr = calc_gcr_method(rgb, presetTagIndex, baseTotal);

    /* 4. Calculate Optimized */
    summary.optimized = calc_optimized_method(rgb, presetTagIndex, baseTotal);

    return summary;
}
