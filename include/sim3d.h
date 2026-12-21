/**
 * SmartInk Tags - CMY/CMYK Ink Optimization
 * File: sim3d.h
 * Description: Genuine interactive 3D OpenGL simulation of the SmartInk
 *              industrial tag printing machine, moving print head, rollers,
 *              CMYK cartridges, extruded 3D tag, lighting, textures, and camera.
 */

#ifndef SIM3D_H
#define SIM3D_H

#include "color_conversion.h"
#include "ml_classifier.h"
#include "rl_optimizer.h"

/* 3D Viewport Bounds (in screen pixel coordinates, top-left origin) */
#define SIM3D_VIEW_X 22
#define SIM3D_VIEW_Y 92
#define SIM3D_VIEW_W 856
#define SIM3D_VIEW_H 628

typedef struct {
    /* Orbit camera parameters */
    float camYaw;      /* Degrees around Y axis */
    float camPitch;    /* Degrees elevation */
    float camDist;     /* Distance from target */
    float camTargetY;  /* Vertical look-at center */

    /* Mouse drag tracking */
    int dragMode;      /* 0: none, 1: orbit rotate, 2: zoom */
    int lastMouseX;
    int lastMouseY;

    /* Printing animation state */
    int isPlaying;       /* 1: animating, 0: paused */
    int useRLMode;       /* 1: RL-Optimized CMYK cartridges, 0: Baseline CMY */
    float printSpeed;    /* Animation speed multiplier */
    float printProgress; /* [0.0 .. 1.0] sweep progress across tag */
    float headPhase;     /* Continuous phase for X-axis carriage sweep */
    float rollerAngle;   /* Cumulative roller rotation in degrees */
    float animTime;      /* Seconds elapsed */

    /* OpenGL texture handle */
    unsigned int bedTextureId;
    int textureInitialized;
} Sim3DState;

/* Initialize 3D simulation state */
void sim3d_init(Sim3DState *sim);

/* Advance animation by dt seconds */
void sim3d_update(Sim3DState *sim, float dt);

/* Render the 3D scene into the designated OpenGL viewport */
void sim3d_render(Sim3DState *sim,
                  RGBColor targetRGB,
                  const MLPredictionResult *mlPred,
                  const RLInferenceResult *rlRes,
                  int viewportX,
                  int viewportY,
                  int viewportHeight,
                  float scale);

/* Camera & simulation helpers */
void sim3d_set_preset_view(Sim3DState *sim, int presetId);
void sim3d_zoom(Sim3DState *sim, float delta);
void sim3d_start_print(Sim3DState *sim);
void sim3d_pause_print(Sim3DState *sim);
void sim3d_reset_print(Sim3DState *sim);
void sim3d_restart_print(Sim3DState *sim);

#endif /* SIM3D_H */
