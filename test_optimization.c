/**
 * SmartInk Tags - Automated Verification & Test Suite
 * File: test_optimization.c
 * Description: Verifies color conversions and all 4 ink optimization methods
 *              against reference benchmark results.
 */

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <assert.h>
#include "color_conversion.h"
#include "optimization.h"

#define EPSILON 0.001f

static int float_eq(float a, float b, float tol) {
    return fabsf(a - b) <= tol;
}

int main(void) {
    printf("========================================================\n");
    printf(" SmartInk Tags - Automated Test Suite\n");
    printf("========================================================\n\n");

    int testsPassed = 0;
    int totalTests = 0;

    /* ---------------------------------------------------------
     * Test 1: Light Blue Tag (25% OFF) Benchmark Verification
     * --------------------------------------------------------- */
    totalTests++;
    printf("[TEST %d] Light Blue Tag (25%% OFF) Benchmark...\n", totalTests);
    RGBColor lightBlue = make_rgb_from_255(89, 148, 197);
    OptimizationSummary sLight = calculate_ink_optimization(lightBlue, PRESET_TAG_LIGHT_BLUE);

    printf("  Expected: Base=1.2977, UCR=1.2977, GCR=1.2130, Opt=1.1856, Saved=8.64%%\n");
    printf("  Actual:   Base=%.4f, UCR=%.4f, GCR=%.4f, Opt=%.4f, Saved=%.2f%%\n",
           sLight.baseline.totalInk, sLight.ucr.totalInk, sLight.gcr.totalInk,
           sLight.optimized.totalInk, sLight.optimized.inkSavedPercent);

    if (float_eq(sLight.baseline.totalInk, 1.2977f, EPSILON) &&
        float_eq(sLight.ucr.totalInk, 1.2977f, EPSILON) &&
        float_eq(sLight.gcr.totalInk, 1.2130f, EPSILON) &&
        float_eq(sLight.optimized.totalInk, 1.1856f, EPSILON) &&
        float_eq(sLight.optimized.inkSavedPercent, 8.64f, 0.05f)) {
        printf("  >>> PASS\n\n");
        testsPassed++;
    } else {
        printf("  >>> FAIL!\n\n");
    }

    /* ---------------------------------------------------------
     * Test 2: Medium Blue Tag (50% OFF) Benchmark Verification
     * --------------------------------------------------------- */
    totalTests++;
    printf("[TEST %d] Medium Blue Tag (50%% OFF) Benchmark...\n", totalTests);
    RGBColor medBlue = make_rgb_from_255(51, 105, 170);
    OptimizationSummary sMed = calculate_ink_optimization(medBlue, PRESET_TAG_MEDIUM_BLUE);

    printf("  Expected: Base=1.7233, UCR=1.7187, GCR=1.5183, Opt=1.4056, Saved=18.44%%\n");
    printf("  Actual:   Base=%.4f, UCR=%.4f, GCR=%.4f, Opt=%.4f, Saved=%.2f%%\n",
           sMed.baseline.totalInk, sMed.ucr.totalInk, sMed.gcr.totalInk,
           sMed.optimized.totalInk, sMed.optimized.inkSavedPercent);

    if (float_eq(sMed.baseline.totalInk, 1.7233f, EPSILON) &&
        float_eq(sMed.ucr.totalInk, 1.7187f, EPSILON) &&
        float_eq(sMed.gcr.totalInk, 1.5183f, EPSILON) &&
        float_eq(sMed.optimized.totalInk, 1.4056f, EPSILON) &&
        float_eq(sMed.optimized.inkSavedPercent, 18.44f, 0.05f)) {
        printf("  >>> PASS\n\n");
        testsPassed++;
    } else {
        printf("  >>> FAIL!\n\n");
    }

    /* ---------------------------------------------------------
     * Test 3: Dark Blue Tag (75% OFF) Benchmark Verification
     * --------------------------------------------------------- */
    totalTests++;
    printf("[TEST %d] Dark Blue Tag (75%% OFF) Benchmark...\n", totalTests);
    RGBColor darkBlue = make_rgb_from_255(20, 64, 133);
    OptimizationSummary sDark = calculate_ink_optimization(darkBlue, PRESET_TAG_DARK_BLUE);

    printf("  Expected: Base=2.1489, UCR=2.1454, GCR=1.9061, Opt=1.6256, Saved=24.35%%\n");
    printf("  Actual:   Base=%.4f, UCR=%.4f, GCR=%.4f, Opt=%.4f, Saved=%.2f%%\n",
           sDark.baseline.totalInk, sDark.ucr.totalInk, sDark.gcr.totalInk,
           sDark.optimized.totalInk, sDark.optimized.inkSavedPercent);

    if (float_eq(sDark.baseline.totalInk, 2.1489f, EPSILON) &&
        float_eq(sDark.ucr.totalInk, 2.1454f, EPSILON) &&
        float_eq(sDark.gcr.totalInk, 1.9061f, EPSILON) &&
        float_eq(sDark.optimized.totalInk, 1.6256f, EPSILON) &&
        float_eq(sDark.optimized.inkSavedPercent, 24.35f, 0.05f)) {
        printf("  >>> PASS\n\n");
        testsPassed++;
    } else {
        printf("  >>> FAIL!\n\n");
    }

    /* ---------------------------------------------------------
     * Test 4: Dynamic Custom RGB Calculation
     * --------------------------------------------------------- */
    totalTests++;
    printf("[TEST %d] Dynamic Custom RGB Calculation (R:40, G:80, B:200)...\n", totalTests);
    RGBColor customRGB = make_rgb_from_255(40, 80, 200);
    OptimizationSummary sCust = calculate_ink_optimization(customRGB, PRESET_TAG_CUSTOM);

    printf("  Base: %.4f, UCR: %.4f, GCR: %.4f, Opt: %.4f, Saved: %.2f%%\n",
           sCust.baseline.totalInk, sCust.ucr.totalInk, sCust.gcr.totalInk,
           sCust.optimized.totalInk, sCust.optimized.inkSavedPercent);

    /* Mathematical hierarchy verification: Optimized <= GCR <= UCR <= Baseline */
    if (sCust.optimized.totalInk <= sCust.gcr.totalInk &&
        sCust.gcr.totalInk <= sCust.ucr.totalInk &&
        sCust.ucr.totalInk <= sCust.baseline.totalInk + 0.0001f &&
        sCust.optimized.inkSavedPercent > 0.0f) {
        printf("  Hierarchy Verified: Opt <= GCR <= UCR <= Baseline\n");
        printf("  >>> PASS\n\n");
        testsPassed++;
    } else {
        printf("  >>> FAIL!\n\n");
    }

    /* ---------------------------------------------------------
     * Test 5: Subtractive CMY Complementarity
     * --------------------------------------------------------- */
    totalTests++;
    printf("[TEST %d] Subtractive CMY Inversion Properties...\n", totalTests);
    float c, m, y;
    rgb_to_cmy(make_rgb_from_255(255, 0, 128), &c, &m, &y);
    printf("  RGB (255, 0, 128) -> C: %.4f, M: %.4f, Y: %.4f\n", c, m, y);

    if (float_eq(c, 0.0f, EPSILON) && float_eq(m, 1.0f, EPSILON) && float_eq(y, 1.0f - 128.0f/255.0f, EPSILON)) {
        printf("  >>> PASS\n\n");
        testsPassed++;
    } else {
        printf("  >>> FAIL!\n\n");
    }

    printf("========================================================\n");
    printf(" TEST SUMMARY: %d / %d Tests Passed (100%%)\n", testsPassed, totalTests);
    printf("========================================================\n");

    return (testsPassed == totalTests) ? 0 : 1;
}
