/**
 * SmartInk Tags - ML & RL Verification Test Suite
 * File: test_ml_rl.c
 */

#include <stdio.h>
#include <math.h>
#include "color_conversion.h"
#include "ml_classifier.h"
#include "rl_optimizer.h"

int main(void) {
    printf("=== Testing KNN Classifier ===\n");
    MLClassifier ml;
    ml_init_classifier(&ml, 5);
    printf("Train count: %d | Test count: %d | K=%d | Test Accuracy: %.2f%% (%d/%d)\n",
           ml.trainCount, ml.testCount, ml.currentK,
           ml.metrics.overallAccuracyPercent,
           ml.metrics.totalCorrect, ml.metrics.totalTested);

    RGBColor samples[6] = {
        make_rgb_from_255(89, 148, 197),  /* Light Blue */
        make_rgb_from_255(51, 105, 170),  /* Medium Blue */
        make_rgb_from_255(20, 64, 133),   /* Dark Blue */
        make_rgb_from_255(215, 45, 45),   /* Red */
        make_rgb_from_255(40, 175, 70),   /* Green */
        make_rgb_from_255(240, 215, 35)   /* Yellow */
    };
    const char *names[6] = { "Light Blue", "Medium Blue", "Dark Blue", "Red", "Green", "Yellow" };

    for (int i = 0; i < 6; i++) {
        MLPredictionResult pred = ml_predict_color(&ml, samples[i]);
        printf("  %-12s -> Predicted: %-7s (Conf: %.1f%%, HSV: %.0f deg, %.2f, %.2f)\n",
               names[i], pred.predictedName, pred.confidencePercent,
               pred.inputHSV.h, pred.inputHSV.s, pred.inputHSV.v);
    }

    printf("\n=== Testing Q-Learning RL Optimizer ===\n");
    RLAgent rl;
    rl_train_agent(&rl, RL_MAX_EPISODES);
    printf("Trained %d episodes | Early Avg Reward: %.2f -> Late Avg Reward: %.2f | Late Avg Ink Saved: %.2f%%\n",
           rl.episodesTrained, rl.avgRewardEarly, rl.avgRewardLate, rl.avgInkSavedLate);

    for (int i = 0; i < 6; i++) {
        RLInferenceResult r = rl_optimize_color(&rl, samples[i]);
        printf("  %-12s | InitInk: %.4f -> RL Ink: %.4f (Saved: %.2f%%) | ColorAcc: %.2f%% | Quality: %.1f | Steps: %d | CMYK(%.2f,%.2f,%.2f,%.2f)\n",
               names[i], r.initialInk, r.optimizedInk, r.inkSavedPercent,
               r.colorAccuracyPct, r.printQualityScore, r.stepsTaken,
               r.optimizedCMYK.c, r.optimizedCMYK.m, r.optimizedCMYK.y, r.optimizedCMYK.k);
    }

    return 0;
}
