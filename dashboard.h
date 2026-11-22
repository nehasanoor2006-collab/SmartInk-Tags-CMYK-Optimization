/**
 * SmartInk Tags - CMY/CMYK Ink Optimization
 * File: dashboard.h
 * Description: Graphical user interface, 10 screen modes, 2D rendering, and layout definitions.
 */

#ifndef DASHBOARD_H
#define DASHBOARD_H

#include "color_conversion.h"
#include "optimization.h"

/* Window Dimensions */
#define WINDOW_WIDTH  1220
#define WINDOW_HEIGHT 780

/* Screen Modes for the 10 Project Report Views */
typedef enum {
    SCREEN_MAIN_MENU           = 0, /* 1. Main Menu Landing Screen */
    SCREEN_TAG_DESCRIPTION     = 1, /* 2. Retail Tag Concept & Description */
    SCREEN_TAG_SELECTION       = 2, /* 3. Three Discount Tags Selection */
    SCREEN_RGB_CUSTOMIZATION   = 3, /* 4. Interactive RGB Colour Customizer */
    SCREEN_COLOR_CONVERSION    = 4, /* 5. RGB to CMY/CMYK Conversion Results */
    SCREEN_INK_OPTIMIZATION    = 5, /* 6. Four Ink Optimization Methods */
    SCREEN_COMPARISON_GRAPH    = 6, /* 7. High-Precision Ink Comparison Bar Chart */
    SCREEN_QR_CODE             = 7, /* 8. Smart Tag QR Code Generation */
    SCREEN_COST_EFFICIENCY     = 8, /* 9. Cost & Production Efficiency Analysis */
    SCREEN_FINAL_OUTPUT        = 9, /* 10. Complete Multi-Panel Dashboard Output */
    NUM_SCREENS                = 10
} ScreenMode;

/* Interactive state structure */
typedef struct {
    int currentScreen;    /* Active screen index [0 .. 9] */
    int selectedPreset;   /* 0: Light Blue, 1: Medium Blue, 2: Dark Blue, -1: Custom */
    RGBColor currentRGB;  /* Active RGB color */
    int r255, g255, b255; /* RGB values in range 0-255 */
    int isDraggingSlider; /* -1: none, 0: R, 1: G, 2: B */
    OptimizationSummary summary; /* Current optimization results */
    int isCapturingAll;   /* 1 if automated batch capture is in progress */
} AppState;

/* Global state access */
extern AppState g_appState;

/* Initialization */
void init_dashboard(void);

/* Rendering function called in glutDisplayFunc */
void render_dashboard(void);

/* Screen navigation */
void switch_screen(int screenIndex);
void capture_all_screenshots(void);

/* Mouse and keyboard event handlers */
void handle_mouse_click(int button, int state, int x, int y);
void handle_mouse_motion(int x, int y);
void handle_keyboard(unsigned char key, int x, int y);

/* Color update helper */
void select_preset_tag(int tagIndex);
void update_custom_rgb(int r, int g, int b);

#endif /* DASHBOARD_H */
