/**
 * SmartInk Tags - CMY/CMYK Ink Optimization
 * File: dashboard.h
 * Description: Graphical user interface, 14 screen modes (including ML, 3D, RL),
 *              2D/3D rendering dispatch, and layout definitions.
 */

#ifndef DASHBOARD_H
#define DASHBOARD_H

#include "color_conversion.h"
#include "optimization.h"
#include "ml_classifier.h"
#include "rl_optimizer.h"
#include "sim3d.h"
#include "navigation.h"

/* Window Dimensions */
#define WINDOW_WIDTH  1220
#define WINDOW_HEIGHT 780

/* Screen Modes: Original 10 Project Screens + 4 ML / 3D / RL Integrated Screens */
typedef enum {
    SCREEN_MAIN_MENU           = 0,  /* 1. Main Menu Landing Screen */
    SCREEN_TAG_DESCRIPTION     = 1,  /* 2. Retail Tag Concept & Description */
    SCREEN_TAG_SELECTION       = 2,  /* 3. Three Discount Tags Selection */
    SCREEN_RGB_CUSTOMIZATION   = 3,  /* 4. Interactive RGB Colour Customizer */
    SCREEN_COLOR_CONVERSION    = 4,  /* 5. RGB to CMY/CMYK Conversion Results */
    SCREEN_INK_OPTIMIZATION    = 5,  /* 6. Four Ink Optimization Methods */
    SCREEN_COMPARISON_GRAPH    = 6,  /* 7. High-Precision Ink Comparison Bar Chart */
    SCREEN_QR_CODE             = 7,  /* 8. Smart Tag QR Code Generation */
    SCREEN_COST_EFFICIENCY     = 8,  /* 9. Cost & Production Efficiency Analysis */
    SCREEN_FINAL_OUTPUT        = 9,  /* 10. Complete Multi-Panel Dashboard Output */
    SCREEN_ML_CLASSIFICATION   = 10, /* 11. KNN ML Classification & Confusion Matrix */
    SCREEN_3D_SIMULATION       = 11, /* 12. Interactive 3D OpenGL Printer Simulation */
    SCREEN_RL_OPTIMIZATION     = 12, /* 13. Q-Learning RL Optimization & Curves */
    SCREEN_ML_RL_COMPARISON    = 13, /* 14. Integrated ML + RL Before/After Comparison */
    NUM_SCREENS                = 14
} ScreenMode;

/* Interactive state structure */
typedef struct {
    int currentScreen;           /* Active screen index [0 .. 13] */
    ScreenNavigation navigation;
    int selectedPreset;          /* 0: Light Blue, 1: Medium Blue, 2: Dark Blue, -1: Custom */
    RGBColor currentRGB;         /* Active RGB color */
    int r255, g255, b255;        /* RGB values in range 0-255 */
    int isDraggingSlider;        /* -1: none, 0: R, 1: G, 2: B */
    OptimizationSummary summary; /* Current heuristic/reference optimization results */

    /* Integrated ML, RL & 3D Subsystems */
    MLClassifier mlModel;
    MLPredictionResult mlPrediction;
    RLAgent rlAgent;
    RLInferenceResult rlResult;
    Sim3DState sim3d;

    int isCapturingAll;          /* 1 if automated batch capture is in progress */
    int textFieldActive;
    int hoveredDashboardCard;
    int activeRgbField;
    char rgbInputBuffer[5];
    int rgbInputLength;
    char printerInputMessage[64];
} AppState;

/* Global state access */
extern AppState g_appState;

/* Initialization */
void init_dashboard(void);

/* Rendering & animation callbacks */
void render_dashboard(void);
void dashboard_reshape(int width, int height);
void update_dashboard_animation(float dt);

/* Screen navigation */
void switch_screen(int screenIndex);
void capture_all_screenshots(void);

/* Mouse, wheel, and keyboard event handlers */
void handle_mouse_click(int button, int state, int x, int y);
void handle_mouse_motion(int x, int y);
void handle_mouse_wheel(int wheel, int direction, int x, int y);
void handle_keyboard(unsigned char key, int x, int y);
void handle_special_key(int key, int x, int y);

/* Color update helpers (triggers ML + RL + Optimization update) */
void select_preset_tag(int tagIndex);
void update_custom_rgb(int r, int g, int b);

#endif /* DASHBOARD_H */
