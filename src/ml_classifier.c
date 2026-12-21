/**
 * SmartInk Tags - CMY/CMYK Ink Optimization
 * File: ml_classifier.c
 * Description: Implementation of K-Nearest Neighbours (KNN) colour classification
 *              using RGB and HSV colour features, synthetic dataset generation,
 *              CSV export, and confusion-matrix evaluation.
 */

#include "ml_classifier.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifdef _WIN32
#include <direct.h>
#endif

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

const char *ML_CLASS_NAMES[ML_NUM_CLASSES] = {
    "Red", "Orange", "Yellow", "Green", "Cyan",
    "Blue", "Purple", "Black", "Grey", "White"
};

const float ML_CLASS_DISPLAY_RGB[ML_NUM_CLASSES][3] = {
    { 0.90f, 0.22f, 0.22f }, /* Red */
    { 0.95f, 0.55f, 0.15f }, /* Orange */
    { 0.92f, 0.85f, 0.20f }, /* Yellow */
    { 0.22f, 0.78f, 0.35f }, /* Green */
    { 0.18f, 0.82f, 0.88f }, /* Cyan */
    { 0.24f, 0.52f, 0.92f }, /* Blue */
    { 0.65f, 0.30f, 0.88f }, /* Purple */
    { 0.18f, 0.19f, 0.22f }, /* Black */
    { 0.55f, 0.58f, 0.62f }, /* Grey */
    { 0.94f, 0.95f, 0.97f }  /* White */
};

/* Deterministic LCG PRNG for reproducible synthetic dataset generation */
static unsigned int s_mlRngState = 20260401u;

static float ml_rand_uniform(float lo, float hi) {
    s_mlRngState = s_mlRngState * 1664525u + 1013904223u;
    float u = (float)((s_mlRngState >> 8) & 0x00FFFFFF) / (float)0x01000000;
    return lo + u * (hi - lo);
}

HSVColor rgb_to_hsv(RGBColor rgb) {
    HSVColor hsv;
    float r = clamp01(rgb.r);
    float g = clamp01(rgb.g);
    float b = clamp01(rgb.b);

    float cmax = max3(r, g, b);
    float cmin = min3(r, g, b);
    float delta = cmax - cmin;

    hsv.v = cmax;
    hsv.s = (cmax > 0.0001f) ? (delta / cmax) : 0.0f;

    if (delta < 0.0001f) {
        hsv.h = 0.0f;
    } else if (cmax == r) {
        hsv.h = 60.0f * fmodf(((g - b) / delta), 6.0f);
    } else if (cmax == g) {
        hsv.h = 60.0f * (((b - r) / delta) + 2.0f);
    } else {
        hsv.h = 60.0f * (((r - g) / delta) + 4.0f);
    }

    if (hsv.h < 0.0f) {
        hsv.h += 360.0f;
    }
    return hsv;
}

RGBColor hsv_to_rgb(float hDeg, float s, float v) {
    hDeg = fmodf(hDeg, 360.0f);
    if (hDeg < 0.0f) hDeg += 360.0f;
    s = clamp01(s);
    v = clamp01(v);

    float c = v * s;
    float x = c * (1.0f - fabsf(fmodf(hDeg / 60.0f, 2.0f) - 1.0f));
    float m = v - c;

    float r1 = 0.0f, g1 = 0.0f, b1 = 0.0f;
    if (hDeg < 60.0f)       { r1 = c; g1 = x; b1 = 0.0f; }
    else if (hDeg < 120.0f) { r1 = x; g1 = c; b1 = 0.0f; }
    else if (hDeg < 180.0f) { r1 = 0.0f; g1 = c; b1 = x; }
    else if (hDeg < 240.0f) { r1 = 0.0f; g1 = x; b1 = c; }
    else if (hDeg < 300.0f) { r1 = x; g1 = 0.0f; b1 = c; }
    else                    { r1 = c; g1 = 0.0f; b1 = x; }

    return make_rgb_normalized(r1 + m, g1 + m, b1 + m);
}

static MLColorSample build_sample_from_rgb(RGBColor rgb, int label) {
    MLColorSample sample;
    sample.rgb = rgb;
    sample.hsv = rgb_to_hsv(rgb);
    float rad = sample.hsv.h * (float)(M_PI / 180.0);
    sample.hx = sample.hsv.s * cosf(rad);
    sample.hy = sample.hsv.s * sinf(rad);
    sample.label = label;
    return sample;
}

/* Generate one realistic synthetic sample for the requested category */
static MLColorSample generate_synthetic_sample(int cls, float noiseAmp) {
    float h = 0.0f, s = 0.0f, v = 0.0f;

    switch (cls) {
        case 0: /* Red (wraps around 0/360 deg) */
            h = ml_rand_uniform(-16.0f, 15.0f);
            if (h < 0.0f) h += 360.0f;
            s = ml_rand_uniform(0.50f, 1.00f);
            v = ml_rand_uniform(0.32f, 1.00f);
            break;
        case 1: /* Orange */
            h = ml_rand_uniform(17.0f, 40.0f);
            s = ml_rand_uniform(0.55f, 1.00f);
            v = ml_rand_uniform(0.48f, 1.00f);
            break;
        case 2: /* Yellow */
            h = ml_rand_uniform(44.0f, 68.0f);
            s = ml_rand_uniform(0.48f, 1.00f);
            v = ml_rand_uniform(0.58f, 1.00f);
            break;
        case 3: /* Green */
            h = ml_rand_uniform(82.0f, 158.0f);
            s = ml_rand_uniform(0.38f, 1.00f);
            v = ml_rand_uniform(0.26f, 0.98f);
            break;
        case 4: /* Cyan */
            h = ml_rand_uniform(168.0f, 194.0f);
            s = ml_rand_uniform(0.42f, 1.00f);
            v = ml_rand_uniform(0.38f, 1.00f);
            break;
        case 5: /* Blue (includes Light, Medium, Dark Blue shades) */
            h = ml_rand_uniform(200.0f, 250.0f);
            s = ml_rand_uniform(0.42f, 1.00f);
            v = ml_rand_uniform(0.28f, 0.98f);
            break;
        case 6: /* Purple / Magenta-Violet */
            h = ml_rand_uniform(260.0f, 326.0f);
            s = ml_rand_uniform(0.38f, 1.00f);
            v = ml_rand_uniform(0.28f, 0.96f);
            break;
        case 7: /* Black */
            h = ml_rand_uniform(0.0f, 360.0f);
            s = ml_rand_uniform(0.00f, 0.45f);
            v = ml_rand_uniform(0.00f, 0.16f);
            break;
        case 8: /* Grey */
            h = ml_rand_uniform(0.0f, 360.0f);
            s = ml_rand_uniform(0.00f, 0.14f);
            v = ml_rand_uniform(0.24f, 0.76f);
            break;
        case 9: /* White */
        default:
            h = ml_rand_uniform(0.0f, 360.0f);
            s = ml_rand_uniform(0.00f, 0.12f);
            v = ml_rand_uniform(0.84f, 1.00f);
            break;
    }

    RGBColor rgb = hsv_to_rgb(h, s, v);
    /* Inject realistic measurement / quantization noise */
    rgb.r = clamp01(rgb.r + ml_rand_uniform(-noiseAmp, noiseAmp));
    rgb.g = clamp01(rgb.g + ml_rand_uniform(-noiseAmp, noiseAmp));
    rgb.b = clamp01(rgb.b + ml_rand_uniform(-noiseAmp, noiseAmp));

    return build_sample_from_rgb(rgb, cls);
}

/* Compute Euclidean distance in combined RGB + HSV feature space */
static float compute_feature_distance(const MLColorSample *a, const MLColorSample *b) {
    float dr = a->rgb.r - b->rgb.r;
    float dg = a->rgb.g - b->rgb.g;
    float db = a->rgb.b - b->rgb.b;
    float dhx = a->hx - b->hx;
    float dhy = a->hy - b->hy;
    float ds = a->hsv.s - b->hsv.s;
    float dv = a->hsv.v - b->hsv.v;

    /* Balanced weights combining RGB and circular HSV channels */
    return sqrtf(1.0f * (dr * dr + dg * dg + db * db) +
                 1.4f * (dhx * dhx + dhy * dhy) +
                 0.6f * (ds * ds + dv * dv));
}

static void export_dataset_csv(const char *path, const MLColorSample *samples, int count) {
    FILE *f = fopen(path, "w");
    if (!f) return;
    fprintf(f, "R,G,B,H_deg,S,V,Label_ID,Label_Name\n");
    for (int i = 0; i < count; i++) {
        fprintf(f, "%.4f,%.4f,%.4f,%.2f,%.4f,%.4f,%d,%s\n",
                samples[i].rgb.r, samples[i].rgb.g, samples[i].rgb.b,
                samples[i].hsv.h, samples[i].hsv.s, samples[i].hsv.v,
                samples[i].label, ML_CLASS_NAMES[samples[i].label]);
    }
    fclose(f);
}

static MLPredictionResult run_knn_query(const MLClassifier *model, RGBColor rgb, int k) {
    MLPredictionResult res;
    memset(&res, 0, sizeof(res));

    if (k < 1) k = 1;
    if (k > ML_MAX_K) k = ML_MAX_K;
    if (k > model->trainCount) k = model->trainCount;

    MLColorSample query = build_sample_from_rgb(rgb, -1);
    res.inputRGB = query.rgb;
    res.inputHSV = query.hsv;
    res.inputCMYK = rgb_to_standard_cmyk(query.rgb);
    res.kUsed = k;

    /* Maintain top-K smallest distances */
    MLNeighbor best[ML_MAX_K];
    for (int i = 0; i < k; i++) {
        best[i].label = 0;
        best[i].distance = 1e9f;
        best[i].rgb = make_rgb_normalized(0.0f, 0.0f, 0.0f);
    }

    for (int i = 0; i < model->trainCount; i++) {
        float d = compute_feature_distance(&query, &model->trainData[i]);
        if (d < best[k - 1].distance) {
            best[k - 1].label = model->trainData[i].label;
            best[k - 1].distance = d;
            best[k - 1].rgb = model->trainData[i].rgb;
            /* Insertion sort step to keep best[0..k-1] ascending */
            for (int j = k - 1; j > 0 && best[j].distance < best[j - 1].distance; j--) {
                MLNeighbor tmp = best[j - 1];
                best[j - 1] = best[j];
                best[j] = tmp;
            }
        }
    }

    /* Inverse-distance weighted voting */
    float totalWeight = 0.0f;
    for (int i = 0; i < k; i++) {
        res.topNeighbors[i] = best[i];
        float w = 1.0f / (best[i].distance + 0.025f);
        res.classScores[best[i].label] += w;
        totalWeight += w;
    }

    int bestClass = 0;
    float bestScore = -1.0f;
    for (int c = 0; c < ML_NUM_CLASSES; c++) {
        if (res.classScores[c] > bestScore) {
            bestScore = res.classScores[c];
            bestClass = c;
        }
    }

    res.predictedClass = bestClass;
    strncpy(res.predictedName, ML_CLASS_NAMES[bestClass], sizeof(res.predictedName) - 1);
    res.predictedName[sizeof(res.predictedName) - 1] = '\0';
    res.confidencePercent = (totalWeight > 0.0001f) ? (bestScore / totalWeight) * 100.0f : 0.0f;

    return res;
}

void ml_evaluate_model(MLClassifier *model, int k) {
    if (k < 1) k = 1;
    if (k > ML_MAX_K) k = ML_MAX_K;
    model->currentK = k;

    memset(&model->metrics, 0, sizeof(model->metrics));
    model->metrics.kValue = k;
    model->metrics.totalTested = model->testCount;

    int classTotals[ML_NUM_CLASSES];
    int classCorrect[ML_NUM_CLASSES];
    memset(classTotals, 0, sizeof(classTotals));
    memset(classCorrect, 0, sizeof(classCorrect));

    for (int i = 0; i < model->testCount; i++) {
        int actual = model->testData[i].label;
        MLPredictionResult pred = run_knn_query(model, model->testData[i].rgb, k);
        int predicted = pred.predictedClass;

        model->metrics.confusionMatrix[actual][predicted]++;
        classTotals[actual]++;
        if (predicted == actual) {
            classCorrect[actual]++;
            model->metrics.totalCorrect++;
        }
    }

    if (model->testCount > 0) {
        model->metrics.overallAccuracyPercent =
            ((float)model->metrics.totalCorrect / (float)model->testCount) * 100.0f;
    }

    for (int c = 0; c < ML_NUM_CLASSES; c++) {
        model->metrics.classAccuracy[c] = (classTotals[c] > 0)
            ? ((float)classCorrect[c] / (float)classTotals[c]) * 100.0f
            : 0.0f;
    }
}

void ml_init_classifier(MLClassifier *model, int k) {
    memset(model, 0, sizeof(*model));

    /* 1. Generate synthetic training dataset (300 samples) */
    s_mlRngState = 20260401u;
    int idx = 0;
    for (int cls = 0; cls < ML_NUM_CLASSES; cls++) {
        for (int n = 0; n < ML_TRAIN_PER_CLASS; n++) {
            model->trainData[idx++] = generate_synthetic_sample(cls, 0.03f);
        }
    }
    model->trainCount = idx;

    /* 2. Generate separate unseen synthetic test dataset (120 samples, higher noise) */
    s_mlRngState = 20260999u;
    idx = 0;
    for (int cls = 0; cls < ML_NUM_CLASSES; cls++) {
        for (int n = 0; n < ML_TEST_PER_CLASS; n++) {
            model->testData[idx++] = generate_synthetic_sample(cls, 0.055f);
        }
    }
    model->testCount = idx;
    model->isTrained = 1;

    /* 3. Export synthetic datasets to data/ for transparency and inspection */
#ifdef _WIN32
    _mkdir("data");
#endif
    export_dataset_csv("data/color_train_synthetic.csv", model->trainData, model->trainCount);
    export_dataset_csv("data/color_test_synthetic.csv", model->testData, model->testCount);

    /* 4. Evaluate model on unseen test samples */
    ml_evaluate_model(model, k);
}

MLPredictionResult ml_predict_color(MLClassifier *model, RGBColor rgb) {
    MLPredictionResult res = run_knn_query(model, rgb, model->currentK);
    model->lastPrediction = res;
    return res;
}
