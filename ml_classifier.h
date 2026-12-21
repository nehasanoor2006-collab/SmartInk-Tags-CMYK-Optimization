/**
 * SmartInk Tags - CMY/CMYK Ink Optimization
 * File: ml_classifier.h
 * Description: Supervised Machine Learning (K-Nearest Neighbours) colour classifier
 *              using extracted RGB and HSV features with a documented synthetic dataset.
 */

#ifndef ML_CLASSIFIER_H
#define ML_CLASSIFIER_H

#include "color_conversion.h"

#define ML_NUM_CLASSES 10
#define ML_TRAIN_PER_CLASS 30
#define ML_TEST_PER_CLASS 12
#define ML_TOTAL_TRAIN (ML_NUM_CLASSES * ML_TRAIN_PER_CLASS)
#define ML_TOTAL_TEST  (ML_NUM_CLASSES * ML_TEST_PER_CLASS)
#define ML_MAX_K 9

/* HSV representation */
typedef struct {
    float h; /* Hue in degrees [0.0, 360.0) */
    float s; /* Saturation [0.0, 1.0] */
    float v; /* Value / Brightness [0.0, 1.0] */
} HSVColor;

/* Single labelled colour sample with extracted RGB & HSV features */
typedef struct {
    RGBColor rgb;
    HSVColor hsv;
    float hx; /* s * cos(h) for circular hue distance */
    float hy; /* s * sin(h) for circular hue distance */
    int label; /* Class index [0 .. ML_NUM_CLASSES - 1] */
} MLColorSample;

/* Neighbour entry for explainability */
typedef struct {
    int label;
    float distance;
    RGBColor rgb;
} MLNeighbor;

/* Live prediction output for a queried tag colour */
typedef struct {
    RGBColor inputRGB;
    HSVColor inputHSV;
    CMYKColor inputCMYK;
    int predictedClass;
    char predictedName[24];
    float confidencePercent;
    float classScores[ML_NUM_CLASSES];
    int kUsed;
    MLNeighbor topNeighbors[ML_MAX_K];
} MLPredictionResult;

/* Evaluation metrics on unseen synthetic test dataset */
typedef struct {
    int kValue;
    int totalTested;
    int totalCorrect;
    float overallAccuracyPercent;
    float classAccuracy[ML_NUM_CLASSES];
    int confusionMatrix[ML_NUM_CLASSES][ML_NUM_CLASSES]; /* [actual][predicted] */
} MLEvaluationMetrics;

/* Complete KNN classifier state */
typedef struct {
    MLColorSample trainData[ML_TOTAL_TRAIN];
    int trainCount;
    MLColorSample testData[ML_TOTAL_TEST];
    int testCount;
    int currentK;
    int isTrained;
    MLEvaluationMetrics metrics;
    MLPredictionResult lastPrediction;
} MLClassifier;

/* Class names lookup */
extern const char *ML_CLASS_NAMES[ML_NUM_CLASSES];
extern const float ML_CLASS_DISPLAY_RGB[ML_NUM_CLASSES][3];

/* Convert RGB [0..1] to HSV (H in [0,360), S in [0,1], V in [0,1]) */
HSVColor rgb_to_hsv(RGBColor rgb);

/* Convert HSV back to RGB [0..1] (used for generating synthetic dataset samples) */
RGBColor hsv_to_rgb(float hDeg, float s, float v);

/* Initialize synthetic training/testing datasets, export CSVs, and evaluate KNN */
void ml_init_classifier(MLClassifier *model, int k);

/* Evaluate KNN model on unseen test set and populate confusion matrix */
void ml_evaluate_model(MLClassifier *model, int k);

/* Predict colour category and confidence score for a given RGB colour */
MLPredictionResult ml_predict_color(MLClassifier *model, RGBColor rgb);

#endif /* ML_CLASSIFIER_H */
