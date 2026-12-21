/**
 * SmartInk Tags - CMY/CMYK Ink Optimization
 * File: rl_optimizer.c
 * Description: Genuine Q-Learning Reinforcement Learning implementation for CMYK
 *              ink optimization using epsilon-greedy exploration, Bellman updates,
 *              reward shaping, and Q-table persistence.
 */

#include "rl_optimizer.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifdef _WIN32
#include <direct.h>
#endif

#define RL_QTABLE_PATH "data/rl_qtable.dat"
#define RL_QTABLE_MAGIC 0x534D5254u /* 'SMRT' */

const char *RL_ACTION_NAMES[RL_NUM_ACTIONS] = {
    "Cyan -0.025",
    "Cyan +0.025",
    "Magenta -0.025",
    "Magenta +0.025",
    "Yellow -0.025",
    "Yellow +0.025",
    "Black (K) +0.025",
    "Black (K) -0.025",
    "GCR Coarse (CMY -0.04, K +0.04)",
    "GCR Fine (CMY -0.015, K +0.015)",
    "Hold / Converge"
};

/* Deterministic LCG PRNG for reproducible RL exploration & training */
static unsigned int s_rlRngState = 987654321u;

static float rl_rand01(void) {
    s_rlRngState = s_rlRngState * 1664525u + 1013904223u;
    return (float)((s_rlRngState >> 8) & 0x00FFFFFF) / (float)0x01000000;
}

static int rl_rand_int(int n) {
    if (n <= 1) return 0;
    int v = (int)(rl_rand01() * (float)n);
    if (v >= n) v = n - 1;
    return v;
}

/* Simulate perceived RGB from CMYK under subtractive optical density model */
static RGBColor simulate_cmyk_to_rgb(CMYKColor cmyk) {
    float cEff = clamp01(cmyk.c + cmyk.k);
    float mEff = clamp01(cmyk.m + cmyk.k);
    float yEff = clamp01(cmyk.y + cmyk.k);
    return make_rgb_normalized(1.0f - cEff, 1.0f - mEff, 1.0f - yEff);
}

static float calc_rgb_error(RGBColor a, RGBColor b) {
    float dr = a.r - b.r;
    float dg = a.g - b.g;
    float db = a.b - b.b;
    return sqrtf(dr * dr + dg * dg + db * db);
}

/* Compute printing quality score [0..100] balancing accuracy, TAC, and K graininess */
static float calc_print_quality(CMYKColor cmyk, RGBColor targetRGB, float colorErr) {
    float c0, m0, y0;
    rgb_to_cmy(targetRGB, &c0, &m0, &y0);
    float maxNeutral = min3(c0, m0, y0);
    float totalInk = cmyk.c + cmyk.m + cmyk.y + cmyk.k;

    float tacPenalty = (totalInk > 1.80f) ? (totalInk - 1.80f) * 14.0f : 0.0f;
    float kGrainLimit = 0.70f * maxNeutral;
    float grainPenalty = (cmyk.k > kGrainLimit) ? (cmyk.k - kGrainLimit) * 35.0f : 0.0f;
    float errPenalty = colorErr * 185.0f;

    float q = 100.0f - errPenalty - tacPenalty - grainPenalty;
    if (q < 0.0f) q = 0.0f;
    if (q > 100.0f) q = 100.0f;
    return q;
}

/* Potential score used for step reward shaping */
static float calc_state_potential(CMYKColor cmyk, RGBColor targetRGB, float baselineInk) {
    RGBColor sim = simulate_cmyk_to_rgb(cmyk);
    float err = calc_rgb_error(targetRGB, sim);
    float totalInk = cmyk.c + cmyk.m + cmyk.y + cmyk.k;
    float quality = calc_print_quality(cmyk, targetRGB, err);

    return 2.4f * (baselineInk - totalInk) - 22.0f * err - 0.035f * (100.0f - quality);
}

/* Discretize continuous printing environment state into [0 .. RL_NUM_STATES - 1] */
static int encode_state(CMYKColor cmyk, RGBColor targetRGB, float baselineInk) {
    float c0, m0, y0;
    rgb_to_cmy(targetRGB, &c0, &m0, &y0);
    float maxNeutral = min3(c0, m0, y0);
    float kCap = 0.70f * maxNeutral;

    /* 1. Remaining neutral ink opportunity (0..3) */
    float remNeutral = min3(cmyk.c, cmyk.m, cmyk.y);
    float kRoom = kCap - cmyk.k;
    float remOpt = (remNeutral < kRoom) ? remNeutral : kRoom;
    if (remOpt < 0.0f) remOpt = 0.0f;

    int remBucket = 0;
    if (remOpt >= 0.16f)      remBucket = 3;
    else if (remOpt >= 0.06f) remBucket = 2;
    else if (remOpt >= 0.02f) remBucket = 1;
    else                      remBucket = 0;

    /* 2. Colour error direction (0..3) */
    float cEff = clamp01(cmyk.c + cmyk.k);
    float mEff = clamp01(cmyk.m + cmyk.k);
    float yEff = clamp01(cmyk.y + cmyk.k);

    float dc = cEff - c0;
    float dm = mEff - m0;
    float dy = yEff - y0;

    int hasPos = (dc > 0.025f || dm > 0.025f || dy > 0.025f || cmyk.k > kCap + 0.02f);
    int hasNeg = (dc < -0.025f || dm < -0.025f || dy < -0.025f);
    int errBucket = 0;
    if (!hasPos && !hasNeg)     errBucket = 0; /* Accurate */
    else if (hasPos && !hasNeg) errBucket = 1; /* Over-inked / too dark */
    else if (!hasPos && hasNeg) errBucket = 2; /* Under-inked / too light */
    else                        errBucket = 3; /* Mixed hue shift */

    /* 3. Ink consumption ratio relative to baseline (0..3) */
    float totalInk = cmyk.c + cmyk.m + cmyk.y + cmyk.k;
    float ratio = (baselineInk > 0.05f) ? (totalInk / baselineInk) : 1.0f;
    int inkBucket = 0;
    if (ratio >= 0.98f)      inkBucket = 3;
    else if (ratio >= 0.88f) inkBucket = 2;
    else if (ratio >= 0.78f) inkBucket = 1;
    else                     inkBucket = 0;

    /* 4. Total Area Coverage / Print Load bucket (0..2) */
    int tacBucket = 0;
    if (totalInk >= 1.95f)      tacBucket = 2;
    else if (totalInk >= 1.40f) tacBucket = 1;
    else                        tacBucket = 0;

    int stateIdx = ((remBucket * 4 + errBucket) * 4 + inkBucket) * 3 + tacBucket;
    if (stateIdx < 0) stateIdx = 0;
    if (stateIdx >= RL_NUM_STATES) stateIdx = RL_NUM_STATES - 1;
    return stateIdx;
}

/* Apply one of the 11 discrete actions to CMYK */
static CMYKColor apply_rl_action(CMYKColor cur, int action) {
    CMYKColor next = cur;
    const float step = 0.025f;

    switch (action) {
        case 0: next.c = clamp01(cur.c - step); break;
        case 1: next.c = clamp01(cur.c + step); break;
        case 2: next.m = clamp01(cur.m - step); break;
        case 3: next.m = clamp01(cur.m + step); break;
        case 4: next.y = clamp01(cur.y - step); break;
        case 5: next.y = clamp01(cur.y + step); break;
        case 6: next.k = clamp01(cur.k + step); break;
        case 7: next.k = clamp01(cur.k - step); break;
        case 8: /* Coarse GCR coordinated step */
            next.c = clamp01(cur.c - 0.04f);
            next.m = clamp01(cur.m - 0.04f);
            next.y = clamp01(cur.y - 0.04f);
            next.k = clamp01(cur.k + 0.04f);
            break;
        case 9: /* Fine GCR coordinated step */
            next.c = clamp01(cur.c - 0.015f);
            next.m = clamp01(cur.m - 0.015f);
            next.y = clamp01(cur.y - 0.015f);
            next.k = clamp01(cur.k + 0.015f);
            break;
        case 10: /* Hold / Converge */
        default:
            break;
    }
    return next;
}

static int select_action_eps_greedy(const RLAgent *agent, int state, float epsilon) {
    if (rl_rand01() < epsilon) {
        return rl_rand_int(RL_NUM_ACTIONS);
    }
    int bestAct = 0;
    float bestQ = agent->qTable[state][0];
    for (int a = 1; a < RL_NUM_ACTIONS; a++) {
        if (agent->qTable[state][a] > bestQ) {
            bestQ = agent->qTable[state][a];
            bestAct = a;
        }
    }
    return bestAct;
}

static float max_q_value(const RLAgent *agent, int state) {
    float best = agent->qTable[state][0];
    for (int a = 1; a < RL_NUM_ACTIONS; a++) {
        if (agent->qTable[state][a] > best) {
            best = agent->qTable[state][a];
        }
    }
    return best;
}

void rl_train_agent(RLAgent *agent, int numEpisodes) {
    if (numEpisodes < 10) numEpisodes = 10;
    if (numEpisodes > RL_MAX_EPISODES) numEpisodes = RL_MAX_EPISODES;

    memset(agent->qTable, 0, sizeof(agent->qTable));
    memset(agent->history, 0, sizeof(agent->history));

    agent->alpha = 0.18f;
    agent->gamma = 0.90f;
    agent->episodesTrained = numEpisodes;
    agent->loadedFromDisk = 0;
    s_rlRngState = 987654321u;

    /* Diverse training colour pool + random samples */
    const int anchorColors[9][3] = {
        { 89, 148, 197 },  /* Light Blue */
        { 51, 105, 170 },  /* Medium Blue */
        { 20, 64, 133 },   /* Dark Blue */
        { 180, 45, 55 },   /* Red */
        { 45, 145, 70 },   /* Green */
        { 210, 125, 35 },  /* Orange */
        { 115, 55, 155 },  /* Purple */
        { 60, 60, 65 },    /* Dark Grey */
        { 195, 185, 65 }   /* Yellow */
    };

    for (int ep = 0; ep < numEpisodes; ep++) {
        float progress = (float)ep / (float)(numEpisodes - 1);
        float epsilon = 0.90f * (1.0f - progress) + 0.05f * progress;

        RGBColor target;
        if (ep % 3 == 0) {
            int idx = ep % 9;
            target = make_rgb_from_255(anchorColors[idx][0], anchorColors[idx][1], anchorColors[idx][2]);
        } else {
            target = make_rgb_normalized(
                0.05f + 0.85f * rl_rand01(),
                0.05f + 0.85f * rl_rand01(),
                0.05f + 0.85f * rl_rand01()
            );
        }

        float c0, m0, y0;
        rgb_to_cmy(target, &c0, &m0, &y0);
        CMYKColor cmyk = { c0, m0, y0, 0.0f };
        float baselineInk = c0 + m0 + y0;

        float epReward = 0.0f;
        for (int step = 0; step < RL_MAX_STEPS; step++) {
            int s = encode_state(cmyk, target, baselineInk);
            int a = select_action_eps_greedy(agent, s, epsilon);

            float prevPot = calc_state_potential(cmyk, target, baselineInk);
            CMYKColor nextCmyk = apply_rl_action(cmyk, a);
            float nextPot = calc_state_potential(nextCmyk, target, baselineInk);

            int sNext = encode_state(nextCmyk, target, baselineInk);
            RGBColor nextSim = simulate_cmyk_to_rgb(nextCmyk);
            float nextErr = calc_rgb_error(target, nextSim);

            /* Shaped step reward */
            float reward = (nextPot - prevPot) * 10.0f - 0.03f;
            int remBucket = sNext / 48;
            int errBucket = (sNext / 12) % 4;
            int done = 0;
            if (a == 10) { /* Hold / Converge terminal action */
                if (remBucket == 0 && errBucket == 0 && nextErr < 0.03f) {
                    reward = 2.00f;
                } else if (remBucket >= 1 || errBucket != 0) {
                    reward = -1.20f;
                } else {
                    reward = 0.50f;
                }
                done = 1;
            }

            /* Q-Learning Bellman Update */
            float tdTarget = done ? reward : (reward + agent->gamma * max_q_value(agent, sNext));
            agent->qTable[s][a] += agent->alpha * (tdTarget - agent->qTable[s][a]);

            cmyk = nextCmyk;
            epReward += reward;
            if (done) break;
        }

        RGBColor finalSim = simulate_cmyk_to_rgb(cmyk);
        float finalErr = calc_rgb_error(target, finalSim);
        float finalInk = cmyk.c + cmyk.m + cmyk.y + cmyk.k;
        float savedPct = (baselineInk > 0.001f) ? ((baselineInk - finalInk) / baselineInk) * 100.0f : 0.0f;
        if (savedPct < 0.0f) savedPct = 0.0f;

        agent->history[ep].episode = ep + 1;
        agent->history[ep].totalReward = epReward;
        agent->history[ep].finalInkSavedPercent = savedPct;
        agent->history[ep].finalColorError = finalErr;
        agent->history[ep].finalPrintQuality = calc_print_quality(cmyk, target, finalErr);
        agent->history[ep].epsilonUsed = epsilon;
    }

    /* Compute early vs late learning summary */
    int window = (numEpisodes >= 40) ? 40 : numEpisodes;
    float sumEarly = 0.0f, sumLate = 0.0f, sumSavedLate = 0.0f;
    for (int i = 0; i < window; i++) {
        sumEarly += agent->history[i].totalReward;
        sumLate += agent->history[numEpisodes - window + i].totalReward;
        sumSavedLate += agent->history[numEpisodes - window + i].finalInkSavedPercent;
    }
    agent->avgRewardEarly = sumEarly / (float)window;
    agent->avgRewardLate = sumLate / (float)window;
    agent->avgInkSavedLate = sumSavedLate / (float)window;

#ifdef _WIN32
    _mkdir("data");
#endif
    rl_save_qtable(agent, RL_QTABLE_PATH);
}

int rl_save_qtable(const RLAgent *agent, const char *filename) {
    FILE *f = fopen(filename, "wb");
    if (!f) return 0;

    unsigned int magic = RL_QTABLE_MAGIC;
    fwrite(&magic, sizeof(unsigned int), 1, f);
    fwrite(&agent->episodesTrained, sizeof(int), 1, f);
    fwrite(&agent->alpha, sizeof(float), 1, f);
    fwrite(&agent->gamma, sizeof(float), 1, f);
    fwrite(&agent->avgRewardEarly, sizeof(float), 1, f);
    fwrite(&agent->avgRewardLate, sizeof(float), 1, f);
    fwrite(&agent->avgInkSavedLate, sizeof(float), 1, f);
    fwrite(agent->qTable, sizeof(agent->qTable), 1, f);
    fwrite(agent->history, sizeof(RLEpisodeMetric), agent->episodesTrained, f);
    fclose(f);
    return 1;
}

int rl_load_qtable(RLAgent *agent, const char *filename) {
    FILE *f = fopen(filename, "rb");
    if (!f) return 0;

    unsigned int magic = 0;
    if (fread(&magic, sizeof(unsigned int), 1, f) != 1 || magic != RL_QTABLE_MAGIC) {
        fclose(f);
        return 0;
    }
    if (fread(&agent->episodesTrained, sizeof(int), 1, f) != 1 ||
        agent->episodesTrained <= 0 || agent->episodesTrained > RL_MAX_EPISODES) {
        fclose(f);
        return 0;
    }

    if (fread(&agent->alpha, sizeof(float), 1, f) != 1 ||
        fread(&agent->gamma, sizeof(float), 1, f) != 1 ||
        fread(&agent->avgRewardEarly, sizeof(float), 1, f) != 1 ||
        fread(&agent->avgRewardLate, sizeof(float), 1, f) != 1 ||
        fread(&agent->avgInkSavedLate, sizeof(float), 1, f) != 1 ||
        fread(agent->qTable, sizeof(agent->qTable), 1, f) != 1 ||
        fread(agent->history, sizeof(RLEpisodeMetric), agent->episodesTrained, f) != (size_t)agent->episodesTrained) {
        fclose(f);
        return 0;
    }

    fclose(f);
    agent->loadedFromDisk = 1;
    return 1;
}

void rl_init_agent(RLAgent *agent) {
    memset(agent, 0, sizeof(*agent));
    if (!rl_load_qtable(agent, RL_QTABLE_PATH)) {
        rl_train_agent(agent, RL_MAX_EPISODES);
    }
}

RLInferenceResult rl_optimize_color(RLAgent *agent, RGBColor targetRGB) {
    RLInferenceResult res;
    memset(&res, 0, sizeof(res));
    res.targetRGB = targetRGB;

    float c0, m0, y0;
    rgb_to_cmy(targetRGB, &c0, &m0, &y0);
    CMYKColor cmyk = { c0, m0, y0, 0.0f };
    float baselineInk = c0 + m0 + y0;

    res.initialCMYK = cmyk;
    res.initialInk = baselineInk;

    /* Log step 0 (initial Baseline state) */
    res.trajectory[0].stepIndex = 0;
    res.trajectory[0].actionTaken = 10;
    res.trajectory[0].cmyk = cmyk;
    res.trajectory[0].totalInk = baselineInk;
    res.trajectory[0].colorError = 0.0f;
    res.trajectory[0].printQuality = calc_print_quality(cmyk, targetRGB, 0.0f);
    res.trajectory[0].reward = 0.0f;

    float totalReward = 0.0f;
    int step = 0;
    for (step = 0; step < RL_MAX_STEPS; step++) {
        int s = encode_state(cmyk, targetRGB, baselineInk);
        int bestAct = select_action_eps_greedy(agent, s, 0.0f); /* Pure greedy policy */

        if (bestAct == 10) {
            break; /* Policy chose to Hold / Converge */
        }

        float prevPot = calc_state_potential(cmyk, targetRGB, baselineInk);
        CMYKColor nextCmyk = apply_rl_action(cmyk, bestAct);
        float nextPot = calc_state_potential(nextCmyk, targetRGB, baselineInk);
        float stepReward = (nextPot - prevPot) * 10.0f - 0.04f;

        /* Safety guard against cycling if greedy step makes no improvement */
        if (fabsf(nextCmyk.c - cmyk.c) < 1e-5f &&
            fabsf(nextCmyk.m - cmyk.m) < 1e-5f &&
            fabsf(nextCmyk.y - cmyk.y) < 1e-5f &&
            fabsf(nextCmyk.k - cmyk.k) < 1e-5f) {
            break;
        }

        cmyk = nextCmyk;
        totalReward += stepReward;

        RGBColor sim = simulate_cmyk_to_rgb(cmyk);
        float err = calc_rgb_error(targetRGB, sim);
        float ink = cmyk.c + cmyk.m + cmyk.y + cmyk.k;

        res.trajectory[step + 1].stepIndex = step + 1;
        res.trajectory[step + 1].actionTaken = bestAct;
        res.trajectory[step + 1].cmyk = cmyk;
        res.trajectory[step + 1].totalInk = ink;
        res.trajectory[step + 1].colorError = err;
        res.trajectory[step + 1].printQuality = calc_print_quality(cmyk, targetRGB, err);
        res.trajectory[step + 1].reward = stepReward;
    }

    res.stepsTaken = step;
    res.optimizedCMYK = cmyk;
    res.simulatedRGB = simulate_cmyk_to_rgb(cmyk);
    res.optimizedInk = cmyk.c + cmyk.m + cmyk.y + cmyk.k;
    res.colorError = calc_rgb_error(targetRGB, res.simulatedRGB);
    res.colorAccuracyPct = 100.0f * (1.0f - res.colorError / 1.73205f);
    if (res.colorAccuracyPct < 0.0f) res.colorAccuracyPct = 0.0f;
    res.printQualityScore = calc_print_quality(cmyk, targetRGB, res.colorError);
    res.cumulativeReward = totalReward;

    if (baselineInk > 0.0001f) {
        res.inkSavedPercent = ((baselineInk - res.optimizedInk) / baselineInk) * 100.0f;
        if (res.inkSavedPercent < 0.0f) res.inkSavedPercent = 0.0f;
    } else {
        res.inkSavedPercent = 0.0f;
    }

    agent->lastResult = res;
    return res;
}
