/**
 * SmartInk Tags - CMY/CMYK Ink Optimization
 * File: rl_optimizer.h
 * Description: Q-Learning Reinforcement Learning agent for CMYK ink optimization.
 *              Defines the MDP state space, 11 discrete ink adjustment actions,
 *              reward function, epsilon-greedy episode training, and Q-table persistence.
 */

#ifndef RL_OPTIMIZER_H
#define RL_OPTIMIZER_H

#include "color_conversion.h"

#define RL_NUM_STATES   192
#define RL_NUM_ACTIONS  11
#define RL_MAX_EPISODES 800
#define RL_MAX_STEPS    25

/* Single step in an inference trajectory */
typedef struct {
    int stepIndex;
    int actionTaken;
    CMYKColor cmyk;
    float totalInk;
    float colorError;
    float printQuality;
    float reward;
} RLStepLog;

/* Training metrics recorded per episode for plotting learning progress */
typedef struct {
    int episode;
    float totalReward;
    float finalInkSavedPercent;
    float finalColorError;
    float finalPrintQuality;
    float epsilonUsed;
} RLEpisodeMetric;

/* Result of running the learned RL policy on a target RGB tag colour */
typedef struct {
    RGBColor targetRGB;
    RGBColor simulatedRGB;
    CMYKColor initialCMYK;
    CMYKColor optimizedCMYK;
    float initialInk;
    float optimizedInk;
    float inkSavedPercent;
    float colorError;         /* Euclidean RGB error in [0, 1.732] */
    float colorAccuracyPct;   /* 100 * (1 - colorError / 1.732) */
    float printQualityScore;  /* [0 .. 100] */
    float cumulativeReward;
    int stepsTaken;
    RLStepLog trajectory[RL_MAX_STEPS + 1];
} RLInferenceResult;

/* Complete Q-Learning Agent */
typedef struct {
    float qTable[RL_NUM_STATES][RL_NUM_ACTIONS];
    float alpha;   /* Learning rate */
    float gamma;   /* Discount factor */
    int episodesTrained;
    int loadedFromDisk;
    RLEpisodeMetric history[RL_MAX_EPISODES];
    float avgRewardEarly;  /* Mean reward of first 40 episodes */
    float avgRewardLate;   /* Mean reward of last 40 episodes */
    float avgInkSavedLate; /* Mean ink saved % in last 40 episodes */
    RLInferenceResult lastResult;
} RLAgent;

extern const char *RL_ACTION_NAMES[RL_NUM_ACTIONS];

/* Initialize RL agent: loads saved Q-table if present, or trains from scratch */
void rl_init_agent(RLAgent *agent);

/* Run full episode-based Q-Learning training and save Q-table to disk */
void rl_train_agent(RLAgent *agent, int numEpisodes);

/* Save and load Q-table & training history */
int rl_save_qtable(const RLAgent *agent, const char *filename);
int rl_load_qtable(RLAgent *agent, const char *filename);

/* Run learned greedy policy on a specific target RGB colour */
RLInferenceResult rl_optimize_color(RLAgent *agent, RGBColor targetRGB);

#endif /* RL_OPTIMIZER_H */
