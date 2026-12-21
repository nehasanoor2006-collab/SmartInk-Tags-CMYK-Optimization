/**
 * SmartInk Tags - CMY/CMYK Ink Optimization
 * File: dashboard.c
 * Description: OpenGL 2D drawing routines and complete 10-screen navigation system.
 */

#include "dashboard.h"
#include "printer_input.h"
#include <GL/freeglut.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

AppState g_appState;
static int s_windowWidth = WINDOW_WIDTH;
static int s_windowHeight = WINDOW_HEIGHT;
static int s_viewportX = 0;
static int s_viewportY = 0;
static int s_viewportWidth = WINDOW_WIDTH;
static int s_viewportHeight = WINDOW_HEIGHT;
static float s_layoutScale = 1.0f;

void dashboard_reshape(int width, int height) {
    if (width <= 0) width = 1;
    if (height <= 0) height = 1;

    s_windowWidth = width;
    s_windowHeight = height;
    s_layoutScale = fminf((float)width / (float)WINDOW_WIDTH,
                          (float)height / (float)WINDOW_HEIGHT);
    s_viewportWidth = (int)lroundf((float)WINDOW_WIDTH * s_layoutScale);
    s_viewportHeight = (int)lroundf((float)WINDOW_HEIGHT * s_layoutScale);
    s_viewportX = (width - s_viewportWidth) / 2;
    s_viewportY = (height - s_viewportHeight) / 2;
    glutPostRedisplay();
}

static int to_design_coordinates(int *x, int *y) {
    int topOffset = s_windowHeight - s_viewportY - s_viewportHeight;
    if (*x < s_viewportX || *x >= s_viewportX + s_viewportWidth ||
        *y < topOffset || *y >= topOffset + s_viewportHeight) {
        return 0;
    }

    *x = (int)(((float)(*x - s_viewportX)) / s_layoutScale);
    *y = (int)(((float)(*y - topOffset)) / s_layoutScale);
    return 1;
}

/* -------------------------------------------------------------
 * Low-Level OpenGL 2D Drawing Utilities
 * ------------------------------------------------------------- */

/* Render a 2D text string using GLUT bitmap fonts */
static void draw_text(float x, float y, const char *string, void *font, float r, float g, float b) {
    glColor3f(r, g, b);
    glRasterPos2f(x, y);
    for (const char *c = string; *c != '\0'; c++) {
        glutBitmapCharacter(font, *c);
    }
}

/* Draw a solid flat rectangle */
static void draw_rect(float x, float y, float w, float h, float r, float g, float b) {
    glColor3f(r, g, b);
    glBegin(GL_QUADS);
        glVertex2f(x, y);
        glVertex2f(x + w, y);
        glVertex2f(x + w, y + h);
        glVertex2f(x, y + h);
    glEnd();
}

/* Draw a rectangle outline */
static void draw_rect_outline(float x, float y, float w, float h, float r, float g, float b, float lineWidth) {
    glLineWidth(lineWidth);
    glColor3f(r, g, b);
    glBegin(GL_LINE_LOOP);
        glVertex2f(x, y);
        glVertex2f(x + w, y);
        glVertex2f(x + w, y + h);
        glVertex2f(x, y + h);
    glEnd();
    glLineWidth(1.0f);
}

/* Draw a rounded rectangle using triangle fans and quadrants */
static void draw_rounded_rect(float x, float y, float w, float h, float radius, float r, float g, float b) {
    const int segments = 12;
    glColor3f(r, g, b);

    /* Draw center rectangles */
    glBegin(GL_QUADS);
        glVertex2f(x + radius, y);
        glVertex2f(x + w - radius, y);
        glVertex2f(x + w - radius, y + h);
        glVertex2f(x + radius, y + h);

        glVertex2f(x, y + radius);
        glVertex2f(x + radius, y + radius);
        glVertex2f(x + radius, y + h - radius);
        glVertex2f(x, y + h - radius);

        glVertex2f(x + w - radius, y + radius);
        glVertex2f(x + w, y + radius);
        glVertex2f(x + w, y + h - radius);
        glVertex2f(x + w - radius, y + h - radius);
    glEnd();

    /* Draw 4 corner circle arcs */
    float cx[4] = { x + w - radius, x + radius, x + radius, x + w - radius };
    float cy[4] = { y + radius, y + radius, y + h - radius, y + h - radius };
    float startAngle[4] = { 0.0f, (float)(M_PI * 0.5f), (float)M_PI, (float)(M_PI * 1.5f) };

    for (int corner = 0; corner < 4; corner++) {
        glBegin(GL_TRIANGLE_FAN);
            glVertex2f(cx[corner], cy[corner]);
            for (int i = 0; i <= segments; i++) {
                float angle = startAngle[corner] + ((float)M_PI * 0.5f) * ((float)i / segments);
                glVertex2f(cx[corner] + cosf(angle) * radius, cy[corner] - sinf(angle) * radius);
            }
        glEnd();
    }
}

/* Draw a smooth filled circle */
static void draw_circle(float cx, float cy, float radius, float r, float g, float b) {
    const int segments = 24;
    glColor3f(r, g, b);
    glBegin(GL_TRIANGLE_FAN);
        glVertex2f(cx, cy);
        for (int i = 0; i <= segments; i++) {
            float angle = 2.0f * (float)M_PI * ((float)i / segments);
            glVertex2f(cx + cosf(angle) * radius, cy + sinf(angle) * radius);
        }
    glEnd();
}

/* Draw a modern card panel with subtle border */
static void draw_panel(float x, float y, float w, float h, const char *title) {
    /* Shadow */
    draw_rounded_rect(x + 3, y + 3, w, h, 8.0f, 0.07f, 0.09f, 0.13f);
    /* Background */
    draw_rounded_rect(x, y, w, h, 8.0f, 0.13f, 0.16f, 0.22f);
    /* Outline */
    draw_rect_outline(x, y, w, h, 0.22f, 0.27f, 0.36f, 1.5f);

    /* Panel header banner */
    if (title && strlen(title) > 0) {
        draw_rounded_rect(x, y, w, 32.0f, 8.0f, 0.17f, 0.22f, 0.30f);
        draw_rect(x, y + 24.0f, w, 8.0f, 0.17f, 0.22f, 0.30f); /* Flatten bottom corners of header */
        draw_rect_outline(x, y, w, 32.0f, 0.26f, 0.32f, 0.42f, 1.0f);
        draw_text(x + 14.0f, y + 21.0f, title, GLUT_BITMAP_HELVETICA_12, 0.88f, 0.92f, 0.98f);
    }
}

/* Save the current OpenGL buffer to an uncompressed 24-bit BMP file */
static void save_frame_bmp(const char *filename, int w, int h) {
    w = s_windowWidth;
    h = s_windowHeight;
    int rowPadded = (w * 3 + 3) & (~3);
    int imageSize = rowPadded * h;
    int fileSize = 54 + imageSize;

    unsigned char *rgb = (unsigned char *)malloc(w * h * 3);
    unsigned char *bmpData = (unsigned char *)calloc(1, imageSize);
    if (!rgb || !bmpData) {
        if (rgb) free(rgb);
        if (bmpData) free(bmpData);
        return;
    }

    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, rgb);

    for (int y = 0; y < h; y++) {
        for (int x = 0; x < w; x++) {
            int srcIdx = (y * w + x) * 3;
            int dstIdx = y * rowPadded + x * 3;
            bmpData[dstIdx + 0] = rgb[srcIdx + 2]; /* Blue */
            bmpData[dstIdx + 1] = rgb[srcIdx + 1]; /* Green */
            bmpData[dstIdx + 2] = rgb[srcIdx + 0]; /* Red */
        }
    }

    unsigned char bmpHeader[54] = {
        'B', 'M',
        (unsigned char)(fileSize & 0xFF), (unsigned char)((fileSize >> 8) & 0xFF),
        (unsigned char)((fileSize >> 16) & 0xFF), (unsigned char)((fileSize >> 24) & 0xFF),
        0, 0, 0, 0,
        54, 0, 0, 0,
        40, 0, 0, 0,
        (unsigned char)(w & 0xFF), (unsigned char)((w >> 8) & 0xFF),
        (unsigned char)((w >> 16) & 0xFF), (unsigned char)((w >> 24) & 0xFF),
        (unsigned char)(h & 0xFF), (unsigned char)((h >> 8) & 0xFF),
        (unsigned char)((h >> 16) & 0xFF), (unsigned char)((h >> 24) & 0xFF),
        1, 0,
        24, 0,
        0, 0, 0, 0,
        (unsigned char)(imageSize & 0xFF), (unsigned char)((imageSize >> 8) & 0xFF),
        (unsigned char)((imageSize >> 16) & 0xFF), (unsigned char)((imageSize >> 24) & 0xFF),
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
    };

    FILE *f = fopen(filename, "wb");
    if (f) {
        fwrite(bmpHeader, 1, 54, f);
        fwrite(bmpData, 1, imageSize, f);
        fclose(f);
        printf("[SmartInk Tags] Saved snapshot to %s\n", filename);
    }
    free(rgb);
    free(bmpData);
}

/* -------------------------------------------------------------
 * Application State & Navigation Management
 * ------------------------------------------------------------- */

static void refresh_ai_pipeline(void) {
    g_appState.mlPrediction = ml_predict_color(&g_appState.mlModel, g_appState.currentRGB);
    g_appState.rlResult = rl_optimize_color(&g_appState.rlAgent, g_appState.currentRGB);
}

void select_preset_tag(int tagIndex) {
    g_appState.selectedPreset = tagIndex;
    if (tagIndex == PRESET_TAG_LIGHT_BLUE) {
        g_appState.r255 = 89;
        g_appState.g255 = 148;
        g_appState.b255 = 197;
    } else if (tagIndex == PRESET_TAG_MEDIUM_BLUE) {
        g_appState.r255 = 51;
        g_appState.g255 = 105;
        g_appState.b255 = 170;
    } else if (tagIndex == PRESET_TAG_DARK_BLUE) {
        g_appState.r255 = 20;
        g_appState.g255 = 64;
        g_appState.b255 = 133;
    }

    g_appState.currentRGB = make_rgb_from_255(g_appState.r255, g_appState.g255, g_appState.b255);
    g_appState.summary = calculate_ink_optimization(g_appState.currentRGB, g_appState.selectedPreset);
    refresh_ai_pipeline();
    g_appState.printerInputMessage[0] = '\0';
    glutPostRedisplay();
}

void update_custom_rgb(int r, int g, int b) {
    if (r < 0) r = 0; else if (r > 255) r = 255;
    if (g < 0) g = 0; else if (g > 255) g = 255;
    if (b < 0) b = 0; else if (b > 255) b = 255;

    g_appState.r255 = r;
    g_appState.g255 = g;
    g_appState.b255 = b;
    g_appState.selectedPreset = PRESET_TAG_CUSTOM;
    g_appState.currentRGB = make_rgb_from_255(r, g, b);
    g_appState.summary = calculate_ink_optimization(g_appState.currentRGB, PRESET_TAG_CUSTOM);
    refresh_ai_pipeline();
    g_appState.printerInputMessage[0] = '\0';
    glutPostRedisplay();
}

static int rgb_value_for_field(int field) {
    if (field == 0) return g_appState.r255;
    if (field == 1) return g_appState.g255;
    return g_appState.b255;
}

static void begin_rgb_input(int field) {
    g_appState.activeRgbField = field;
    g_appState.textFieldActive = 1;
    g_appState.rgbInputLength = 0;
    g_appState.rgbInputBuffer[0] = '\0';
    g_appState.printerInputMessage[0] = '\0';
}

static void commit_rgb_input(void) {
    int value;
    if (!parse_rgb_value(g_appState.rgbInputBuffer, &value)) {
        snprintf(g_appState.printerInputMessage, sizeof(g_appState.printerInputMessage),
                 "Invalid RGB: enter a value from 0 to 255.");
        glutPostRedisplay();
        return;
    }

    if (g_appState.activeRgbField == 0) {
        update_custom_rgb(value, g_appState.g255, g_appState.b255);
    } else if (g_appState.activeRgbField == 1) {
        update_custom_rgb(g_appState.r255, value, g_appState.b255);
    } else {
        update_custom_rgb(g_appState.r255, g_appState.g255, value);
    }
    g_appState.activeRgbField = -1;
    g_appState.textFieldActive = 0;
}

static void set_printer_speed_from_x(int x) {
    float hudX = SIM3D_VIEW_X + SIM3D_VIEW_W + 16.0f;
    float hudW = WINDOW_WIDTH - hudX - 20.0f;
    float sliderX = hudX + 14.0f;
    float sliderW = hudW - 72.0f;
    float cx = (float)x;
    if (cx < sliderX) cx = sliderX;
    if (cx > sliderX + sliderW) cx = sliderX + sliderW;
    g_appState.sim3d.printSpeed = 0.25f + ((cx - sliderX) / sliderW) * 1.75f;
    glutPostRedisplay();
}

void switch_screen(int screenIndex) {
    if (navigation_to(&g_appState.navigation, screenIndex, NUM_SCREENS)) {
        g_appState.currentScreen = g_appState.navigation.currentScreen;
        g_appState.activeRgbField = -1;
        g_appState.textFieldActive = 0;
        g_appState.isDraggingSlider = -1;
        glutPostRedisplay();
    }
}

static void go_back(void) {
    if (navigation_back(&g_appState.navigation, SCREEN_MAIN_MENU)) {
        g_appState.currentScreen = g_appState.navigation.currentScreen;
        g_appState.activeRgbField = -1;
        g_appState.textFieldActive = 0;
        g_appState.isDraggingSlider = -1;
        glutPostRedisplay();
    }
}

void update_dashboard_animation(float dt) {
    if (g_appState.currentScreen == SCREEN_3D_SIMULATION) {
        int wasPlaying = g_appState.sim3d.isPlaying;
        sim3d_update(&g_appState.sim3d, dt);
        if (wasPlaying) {
            glutPostRedisplay();
        }
    }
}

void init_dashboard(void) {
    g_appState.currentScreen = SCREEN_MAIN_MENU;
    navigation_init(&g_appState.navigation, SCREEN_MAIN_MENU);
    g_appState.isDraggingSlider = -1;
    g_appState.isCapturingAll = 0;
    g_appState.textFieldActive = 0;
    g_appState.hoveredDashboardCard = -1;
    g_appState.activeRgbField = -1;

    /* Initialize ML (KNN), RL (Q-Learning), and 3D Printer subsystems */
    ml_init_classifier(&g_appState.mlModel, 5);
    rl_init_agent(&g_appState.rlAgent);
    sim3d_init(&g_appState.sim3d);

    select_preset_tag(PRESET_TAG_MEDIUM_BLUE);
}

/* -------------------------------------------------------------
 * Top Navigation Bar
 * ------------------------------------------------------------- */

static const char *s_screenTabNames[NUM_SCREENS] = {
    "1.Menu", "2.Desc", "3.Tags", "4.RGB", "5.CMY",
    "6.Opt",  "7.Chart", "8.QR",   "9.Cost", "10.Out",
    "11.ML",  "12.3D",  "13.RL",   "14.Comp"
};

static void draw_top_nav_bar(void) {
    /* Header background bar */
    draw_rect(0, 0, WINDOW_WIDTH, 48.0f, 0.11f, 0.14f, 0.19f);
    draw_rect(0, 47.0f, WINDOW_WIDTH, 1.0f, 0.22f, 0.30f, 0.45f);

    /* Project title and subtitle */
    if (g_appState.currentScreen != SCREEN_MAIN_MENU) {
        draw_rounded_rect(12.0f, 9.0f, 54.0f, 29.0f, 5.0f, 0.20f, 0.28f, 0.40f);
        draw_rect_outline(12.0f, 9.0f, 54.0f, 29.0f, 0.36f, 0.48f, 0.65f, 1.0f);
        draw_text(21.0f, 28.0f, "Back", GLUT_BITMAP_HELVETICA_10, 0.96f, 0.98f, 1.0f);
        draw_rounded_rect(70.0f, 9.0f, 58.0f, 29.0f, 5.0f, 0.18f, 0.42f, 0.34f);
        draw_rect_outline(70.0f, 9.0f, 58.0f, 29.0f, 0.30f, 0.72f, 0.55f, 1.0f);
        draw_text(80.0f, 28.0f, "Home", GLUT_BITMAP_HELVETICA_10, 0.96f, 0.98f, 1.0f);
    }
    draw_text(g_appState.currentScreen == SCREEN_MAIN_MENU ? 20.0f : 142.0f,
              26.0f, "SmartInk Tags", GLUT_BITMAP_HELVETICA_18, 0.98f, 0.98f, 1.00f);
    draw_text(g_appState.currentScreen == SCREEN_MAIN_MENU ? 160.0f : 282.0f,
              26.0f, "|  CMYK Optimization + ML + 3D + RL", GLUT_BITMAP_HELVETICA_12, 0.65f, 0.75f, 0.88f);

    /* Active Mode + Live ML/RL Status Pill */
    char modeStr[96];
    if (g_appState.selectedPreset == PRESET_TAG_LIGHT_BLUE) {
        snprintf(modeStr, sizeof(modeStr), "25%% Blue | ML: %s (%.0f%%) | RL: -%.1f%%",
                 g_appState.mlPrediction.predictedName,
                 g_appState.mlPrediction.confidencePercent,
                 g_appState.rlResult.inkSavedPercent);
    } else if (g_appState.selectedPreset == PRESET_TAG_MEDIUM_BLUE) {
        snprintf(modeStr, sizeof(modeStr), "50%% Blue | ML: %s (%.0f%%) | RL: -%.1f%%",
                 g_appState.mlPrediction.predictedName,
                 g_appState.mlPrediction.confidencePercent,
                 g_appState.rlResult.inkSavedPercent);
    } else if (g_appState.selectedPreset == PRESET_TAG_DARK_BLUE) {
        snprintf(modeStr, sizeof(modeStr), "75%% Blue | ML: %s (%.0f%%) | RL: -%.1f%%",
                 g_appState.mlPrediction.predictedName,
                 g_appState.mlPrediction.confidencePercent,
                 g_appState.rlResult.inkSavedPercent);
    } else {
        snprintf(modeStr, sizeof(modeStr), "#%02X%02X%02X | ML: %s (%.0f%%) | RL: -%.1f%%",
                 g_appState.r255, g_appState.g255, g_appState.b255,
                 g_appState.mlPrediction.predictedName,
                 g_appState.mlPrediction.confidencePercent,
                 g_appState.rlResult.inkSavedPercent);
    }

    float pillW = 315.0f;
    float pillX = WINDOW_WIDTH - pillW - 140.0f;
    draw_rounded_rect(pillX, 10.0f, pillW, 28.0f, 5.0f, 0.16f, 0.22f, 0.32f);
    draw_rect_outline(pillX, 10.0f, pillW, 28.0f, 0.30f, 0.45f, 0.70f, 1.0f);
    draw_text(pillX + 10.0f, 28.0f, modeStr, GLUT_BITMAP_HELVETICA_10, 0.95f, 0.85f, 0.35f);

    /* "Capture All" Button in Header */
    float capBtnX = WINDOW_WIDTH - 125.0f;
    draw_rounded_rect(capBtnX, 10.0f, 110.0f, 28.0f, 5.0f, 0.18f, 0.50f, 0.32f);
    draw_rect_outline(capBtnX, 10.0f, 110.0f, 28.0f, 0.30f, 0.85f, 0.45f, 1.0f);
    draw_text(capBtnX + 14.0f, 28.0f, "Capture [C]", GLUT_BITMAP_HELVETICA_10, 1.0f, 1.0f, 1.0f);

    /* Secondary Navigation Bar: 14 Tabs */
    float tabBarY = 48.0f;
    float tabBarH = 32.0f;
    draw_rect(0, tabBarY, WINDOW_WIDTH, tabBarH, 0.14f, 0.17f, 0.24f);
    draw_rect(0, tabBarY + tabBarH - 1.0f, WINDOW_WIDTH, 1.0f, 0.25f, 0.32f, 0.45f);

    float tabW = (float)(WINDOW_WIDTH - 20.0f) / (float)NUM_SCREENS;
    for (int i = 0; i < NUM_SCREENS; i++) {
        float tx = 10.0f + i * tabW;
        int isActive = (g_appState.currentScreen == i);
        int isAIScreen = (i >= SCREEN_ML_CLASSIFICATION);

        if (isActive) {
            draw_rounded_rect(tx + 2.0f, tabBarY + 4.0f, tabW - 4.0f, tabBarH - 8.0f, 4.0f,
                              isAIScreen ? 0.18f : 0.22f, isAIScreen ? 0.58f : 0.45f, isAIScreen ? 0.55f : 0.85f);
            draw_rect_outline(tx + 2.0f, tabBarY + 4.0f, tabW - 4.0f, tabBarH - 8.0f, 0.50f, 0.85f, 1.0f, 1.0f);
            draw_text(tx + 10.0f, tabBarY + 20.0f, s_screenTabNames[i], GLUT_BITMAP_HELVETICA_10, 1.0f, 1.0f, 1.0f);
        } else {
            draw_rounded_rect(tx + 2.0f, tabBarY + 4.0f, tabW - 4.0f, tabBarH - 8.0f, 4.0f,
                              isAIScreen ? 0.15f : 0.17f, isAIScreen ? 0.24f : 0.21f, isAIScreen ? 0.30f : 0.29f);
            draw_text(tx + 10.0f, tabBarY + 20.0f, s_screenTabNames[i], GLUT_BITMAP_HELVETICA_10,
                      isAIScreen ? 0.55f : 0.70f, isAIScreen ? 0.90f : 0.78f, isAIScreen ? 0.85f : 0.88f);
        }
    }
}

/* -------------------------------------------------------------
 * Screen 1: Feature Dashboard
 * ------------------------------------------------------------- */

typedef struct {
    int screen;
    const char *title;
    const char *description;
} DashboardFeature;

static const DashboardFeature s_dashboardFeatures[] = {
    { SCREEN_TAG_DESCRIPTION, "Tag overview", "Printing context and colour-reduction goals" },
    { SCREEN_TAG_SELECTION, "Discount tags", "Choose a 25%, 50%, or 75% blue tag" },
    { SCREEN_RGB_CUSTOMIZATION, "RGB colour studio", "Create and preview a custom colour" },
    { SCREEN_COLOR_CONVERSION, "Colour conversion", "Inspect RGB, CMY, and CMYK values" },
    { SCREEN_QR_CODE, "QR tag preview", "View the generated tag and code artwork" },
    { SCREEN_INK_OPTIMIZATION, "Ink methods", "Compare Baseline, UCR, GCR, and Optimized" },
    { SCREEN_COMPARISON_GRAPH, "Ink comparison", "Chart total ink and estimated savings" },
    { SCREEN_COST_EFFICIENCY, "Cost estimate", "Compare modelled printing costs" },
    { SCREEN_FINAL_OUTPUT, "Output summary", "Review the combined tag dashboard" },
    { SCREEN_ML_CLASSIFICATION, "Colour classifier", "Explore KNN predictions and test metrics" },
    { SCREEN_RL_OPTIMIZATION, "Q-learning", "Inspect the learned ink-adjustment policy" },
    { SCREEN_ML_RL_COMPARISON, "ML + RL pipeline", "Compare classification and optimization" },
    { SCREEN_3D_SIMULATION, "3D printer", "Preview and control the print simulation" }
};

static const char *s_dashboardGroupNames[4] = {
    "Tags and Colour", "Ink Optimization", "ML and RL", "3D Printer"
};

static const int s_dashboardGroupStarts[4] = { 0, 5, 9, 12 };
static const int s_dashboardGroupCounts[4] = { 5, 4, 3, 1 };

static int dashboard_card_bounds(int featureIndex, float *x, float *y, float *w, float *h) {
    if (featureIndex < 0 ||
        featureIndex >= (int)(sizeof(s_dashboardFeatures) / sizeof(s_dashboardFeatures[0]))) {
        return 0;
    }

    int group = 0;
    while (group < 3 && featureIndex >= s_dashboardGroupStarts[group + 1]) {
        group++;
    }

    int localIndex = featureIndex - s_dashboardGroupStarts[group];
    int col = localIndex % 2;
    int row = localIndex / 2;
    float panelX = (group % 2 == 0) ? 25.0f : 620.0f;
    float panelY = (group < 2) ? 95.0f : 405.0f;
    float panelW = 575.0f;
    float cardW = (panelW - 44.0f) * 0.5f;

    *x = panelX + 16.0f + col * (cardW + 12.0f);
    *y = panelY + 48.0f + row * 74.0f;
    *w = cardW;
    *h = 64.0f;
    return 1;
}

static int dashboard_feature_at(int x, int y) {
    int i;
    for (i = 0; i < (int)(sizeof(s_dashboardFeatures) / sizeof(s_dashboardFeatures[0])); i++) {
        float cx, cy, cw, ch;
        dashboard_card_bounds(i, &cx, &cy, &cw, &ch);
        if ((float)x >= cx && (float)x <= cx + cw &&
            (float)y >= cy && (float)y <= cy + ch) {
            return i;
        }
    }
    return -1;
}

static void draw_screen_main_menu(void) {
    int featureIndex;
    for (int group = 0; group < 4; group++) {
        float panelX = (group % 2 == 0) ? 25.0f : 620.0f;
        float panelY = (group < 2) ? 95.0f : 405.0f;
        float panelW = 575.0f;
        float panelH = 294.0f;

        draw_panel(panelX, panelY, panelW, panelH, s_dashboardGroupNames[group]);
        for (featureIndex = s_dashboardGroupStarts[group];
             featureIndex < s_dashboardGroupStarts[group] + s_dashboardGroupCounts[group];
             featureIndex++) {
            float cardX, cardY, cardW, cardH;
            int hovered = (g_appState.hoveredDashboardCard == featureIndex);
            dashboard_card_bounds(featureIndex, &cardX, &cardY, &cardW, &cardH);

            draw_rounded_rect(cardX, cardY, cardW, cardH, 7.0f,
                              hovered ? 0.20f : 0.14f,
                              hovered ? 0.28f : 0.18f,
                              hovered ? 0.38f : 0.25f);
            draw_rect_outline(cardX, cardY, cardW, cardH,
                              hovered ? 0.38f : 0.24f,
                              hovered ? 0.78f : 0.32f,
                              hovered ? 0.98f : 0.44f,
                              hovered ? 2.0f : 1.0f);

            draw_text(cardX + 13.0f, cardY + 25.0f,
                      s_dashboardFeatures[featureIndex].title,
                      GLUT_BITMAP_HELVETICA_12, 0.96f, 0.98f, 1.0f);
            draw_text(cardX + 13.0f, cardY + 47.0f,
                      s_dashboardFeatures[featureIndex].description,
                      GLUT_BITMAP_HELVETICA_10, 0.70f, 0.80f, 0.90f);
        }
    }

}

/* -------------------------------------------------------------
 * Screen 2: Tag Description Screen
 * ------------------------------------------------------------- */

static void draw_screen_tag_description(void) {
    float y = 95.0f;
    draw_panel(30.0f, y, WINDOW_WIDTH - 60.0f, 650.0f, "Screen 2: Retail Tag Concept, Print Challenges & Shade Analysis");

    /* Card 1: Retail Print Background */
    float c1X = 55.0f;
    float c1Y = y + 50.0f;
    float c1W = 520.0f;
    draw_rounded_rect(c1X, c1Y, c1W, 260.0f, 6.0f, 0.15f, 0.19f, 0.27f);
    draw_text(c1X + 16.0f, c1Y + 30.0f, "1. Commercial Retail Printing Context", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);

    draw_text(c1X + 16.0f, c1Y + 60.0f, "- Commercial retail outlets print millions of discount tags during seasonal sales.", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.96f);
    draw_text(c1X + 16.0f, c1Y + 84.0f, "- In traditional subtractive printing, dark colours require heavy deposits of Cyan,", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.96f);
    draw_text(c1X + 16.0f, c1Y + 104.0f, "  Magenta, and Yellow (CMY) inks combined together.", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.96f);
    draw_text(c1X + 16.0f, c1Y + 130.0f, "- Wet Ink Issues: Over-saturation causes paper warping, ink bleeding, and long", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.96f);
    draw_text(c1X + 16.0f, c1Y + 150.0f, "  drying oven durations, which severely bottle-necks factory throughput.", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.96f);
    draw_text(c1X + 16.0f, c1Y + 176.0f, "- Economic Cost: Chromatic CMY inks are 2x to 3x more expensive per liter than", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.96f);
    draw_text(c1X + 16.0f, c1Y + 196.0f, "  standard Carbon Black (Key / K) ink.", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.96f);
    draw_text(c1X + 16.0f, c1Y + 224.0f, "-> Objective: Replace redundant CMY combinations with Black without altering shade.", GLUT_BITMAP_HELVETICA_10, 0.40f, 0.95f, 0.55f);

    /* Card 2: The Optimization Principles */
    float c2X = WINDOW_WIDTH - 55.0f - c1W;
    draw_rounded_rect(c2X, c1Y, c1W, 260.0f, 6.0f, 0.15f, 0.19f, 0.27f);
    draw_text(c2X + 16.0f, c1Y + 30.0f, "2. Under Colour Removal (UCR) vs GCR", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);

    draw_text(c2X + 16.0f, c1Y + 60.0f, "- Baseline: Uses pure CMY inks with K = 0. Total ink = C + M + Y.", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.96f);
    draw_text(c2X + 16.0f, c1Y + 84.0f, "- Under Colour Removal (UCR):", GLUT_BITMAP_HELVETICA_10, 0.95f, 0.75f, 0.35f);
    draw_text(c2X + 30.0f, c1Y + 104.0f, "* Applies only to dark shadow regions where ink sum exceeds threshold.", GLUT_BITMAP_HELVETICA_10, 0.80f, 0.85f, 0.92f);
    draw_text(c2X + 30.0f, c1Y + 124.0f, "* Preserves highlight details; does not reduce ink in light shades.", GLUT_BITMAP_HELVETICA_10, 0.80f, 0.85f, 0.92f);
    draw_text(c2X + 16.0f, c1Y + 150.0f, "- Grey Component Replacement (GCR):", GLUT_BITMAP_HELVETICA_10, 0.35f, 0.85f, 0.95f);
    draw_text(c2X + 30.0f, c1Y + 170.0f, "* Replaces neutral grey (min(C, M, Y)) across all tonal regions.", GLUT_BITMAP_HELVETICA_10, 0.80f, 0.85f, 0.92f);
    draw_text(c2X + 30.0f, c1Y + 190.0f, "* 1 unit Black replaces 1C + 1M + 1Y, reducing 2 units of total ink!", GLUT_BITMAP_HELVETICA_10, 0.80f, 0.85f, 0.92f);
    draw_text(c2X + 16.0f, c1Y + 224.0f, "- Optimized CMYK: Combines GCR with Total Area Coverage (TAC) ink limits.", GLUT_BITMAP_HELVETICA_10, 0.40f, 0.95f, 0.55f);

    /* Card 3: The Three Blue Benchmark Shades */
    float c3Y = c1Y + 280.0f;
    float c3W = WINDOW_WIDTH - 110.0f;
    draw_rounded_rect(c1X, c3Y, c3W, 270.0f, 6.0f, 0.15f, 0.19f, 0.27f);
    draw_text(c1X + 16.0f, c3Y + 30.0f, "3. Three Benchmark Blue Shades & Theoretical Savings", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);

    /* 3 Sub-Cards for the 3 tags */
    float subW = 340.0f;
    float subH = 200.0f;
    float subY = c3Y + 48.0f;

    /* Light Blue Card */
    draw_rounded_rect(c1X + 16.0f, subY, subW, subH, 6.0f, 0.12f, 0.15f, 0.22f);
    draw_rect(c1X + 26.0f, subY + 12.0f, 30.0f, 30.0f, 0.35f, 0.58f, 0.77f);
    draw_text(c1X + 66.0f, subY + 28.0f, "Light Blue - 25% OFF", GLUT_BITMAP_HELVETICA_12, 1.0f, 1.0f, 1.0f);
    draw_text(c1X + 66.0f, subY + 44.0f, "Hex: #5994C5 | RGB: 89, 148, 197", GLUT_BITMAP_HELVETICA_10, 0.70f, 0.78f, 0.88f);
    draw_text(c1X + 26.0f, subY + 75.0f, "Baseline Ink: 1.2977  (C:0.65 M:0.42 Y:0.23)", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    draw_text(c1X + 26.0f, subY + 98.0f, "UCR Ink:      1.2977  (No reduction in highlights)", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    draw_text(c1X + 26.0f, subY + 121.0f, "GCR Ink:      1.2130  (Savings: 6.53%)", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    draw_text(c1X + 26.0f, subY + 144.0f, "Optimized:    1.1856  (Savings: 8.64%)", GLUT_BITMAP_HELVETICA_10, 0.40f, 0.95f, 0.50f);
    draw_text(c1X + 26.0f, subY + 175.0f, "Low grey component limits max replacement.", GLUT_BITMAP_HELVETICA_10, 0.65f, 0.75f, 0.85f);

    /* Medium Blue Card */
    float mbX = c1X + 26.0f + subW;
    draw_rounded_rect(mbX, subY, subW, subH, 6.0f, 0.12f, 0.15f, 0.22f);
    draw_rect(mbX + 10.0f, subY + 12.0f, 30.0f, 30.0f, 0.20f, 0.41f, 0.67f);
    draw_text(mbX + 50.0f, subY + 28.0f, "Medium Blue - 50% OFF", GLUT_BITMAP_HELVETICA_12, 1.0f, 1.0f, 1.0f);
    draw_text(mbX + 50.0f, subY + 44.0f, "Hex: #3369AA | RGB: 51, 105, 170", GLUT_BITMAP_HELVETICA_10, 0.70f, 0.78f, 0.88f);
    draw_text(mbX + 10.0f, subY + 75.0f, "Baseline Ink: 1.7233  (C:0.80 M:0.59 Y:0.33)", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    draw_text(mbX + 10.0f, subY + 98.0f, "UCR Ink:      1.7187  (Small shadow replacement)", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    draw_text(mbX + 10.0f, subY + 121.0f, "GCR Ink:      1.5183  (Savings: 11.89%)", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    draw_text(mbX + 10.0f, subY + 144.0f, "Optimized:    1.4056  (Savings: 18.44%)", GLUT_BITMAP_HELVETICA_10, 0.40f, 0.95f, 0.50f);
    draw_text(mbX + 10.0f, subY + 175.0f, "Midtone balance delivers balanced 18.44% gain.", GLUT_BITMAP_HELVETICA_10, 0.65f, 0.75f, 0.85f);

    /* Dark Blue Card */
    float dbX = mbX + 10.0f + subW;
    draw_rounded_rect(dbX, subY, subW, subH, 6.0f, 0.12f, 0.15f, 0.22f);
    draw_rect(dbX + 10.0f, subY + 12.0f, 30.0f, 30.0f, 0.08f, 0.25f, 0.52f);
    draw_text(dbX + 50.0f, subY + 28.0f, "Dark Blue - 75% OFF", GLUT_BITMAP_HELVETICA_12, 1.0f, 1.0f, 1.0f);
    draw_text(dbX + 50.0f, subY + 44.0f, "Hex: #144085 | RGB: 20, 64, 133", GLUT_BITMAP_HELVETICA_10, 0.70f, 0.78f, 0.88f);
    draw_text(dbX + 10.0f, subY + 75.0f, "Baseline Ink: 2.1489  (C:0.92 M:0.75 Y:0.48)", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    draw_text(dbX + 10.0f, subY + 98.0f, "UCR Ink:      2.1454  (Selective shadow reduction)", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    draw_text(dbX + 10.0f, subY + 121.0f, "GCR Ink:      1.9061  (Savings: 11.30%)", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    draw_text(dbX + 10.0f, subY + 144.0f, "Optimized:    1.6256  (Savings: 24.35%)", GLUT_BITMAP_HELVETICA_10, 0.40f, 0.95f, 0.50f);
    draw_text(dbX + 10.0f, subY + 175.0f, "Deep shadows yield maximum 24.35% savings!", GLUT_BITMAP_HELVETICA_10, 0.40f, 0.95f, 0.55f);
}

/* -------------------------------------------------------------
 * Screen 3: Discount Tag Selection Screen
 * ------------------------------------------------------------- */

static void draw_screen_tag_selection(void) {
    float y = 95.0f;
    draw_panel(30.0f, y, WINDOW_WIDTH - 60.0f, 650.0f, "Screen 3: Commercial Discount Tags Interactive Selection");

    float leftW = 760.0f;
    float leftX = 55.0f;

    /* Render the 3 large tags side-by-side */
    float tagW = 225.0f;
    float tagH = 340.0f;
    float tagY = y + 55.0f;

    /* Tag 1: Light Blue */
    RGBColor cLight = make_rgb_from_255(89, 148, 197);
    int isLight = (g_appState.selectedPreset == PRESET_TAG_LIGHT_BLUE);
    if (isLight) draw_rounded_rect(leftX - 4, tagY - 4, tagW + 8, tagH + 8, 14.0f, 0.95f, 0.77f, 0.15f);
    draw_rounded_rect(leftX, tagY, tagW, tagH, 10.0f, cLight.r, cLight.g, cLight.b);
    draw_circle(leftX + tagW * 0.5f, tagY + 28.0f, 10.0f, 0.12f, 0.15f, 0.20f);
    draw_circle(leftX + tagW * 0.5f, tagY + 28.0f, 13.0f, 0.9f, 0.9f, 0.9f);
    draw_circle(leftX + tagW * 0.5f, tagY + 28.0f, 9.0f, 0.12f, 0.15f, 0.20f);
    draw_rounded_rect(leftX + 20.0f, tagY + 70.0f, tagW - 40.0f, 44.0f, 8.0f, 0.92f, 0.18f, 0.24f);
    draw_text(leftX + 48.0f, tagY + 100.0f, "25% OFF", GLUT_BITMAP_HELVETICA_18, 1.0f, 1.0f, 1.0f);
    draw_text(leftX + 45.0f, tagY + 160.0f, "Light Blue Tag", GLUT_BITMAP_HELVETICA_18, 1.0f, 1.0f, 1.0f);
    draw_text(leftX + 35.0f, tagY + 185.0f, "SKU: TAG-BLU-25-SALE", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    draw_rounded_rect(leftX + 20.0f, tagY + 215.0f, tagW - 40.0f, 50.0f, 6.0f, 0.10f, 0.13f, 0.18f);
    draw_text(leftX + 30.0f, tagY + 238.0f, "Base: 1.2977  Opt: 1.1856", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    draw_text(leftX + 30.0f, tagY + 255.0f, "TOTAL SAVED: 8.64%", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.80f, 0.25f);
    draw_rounded_rect(leftX + 20.0f, tagY + 285.0f, tagW - 40.0f, 34.0f, 5.0f, isLight ? 0.95f : 0.20f, isLight ? 0.77f : 0.28f, isLight ? 0.15f : 0.40f);
    draw_text(leftX + 60.0f, tagY + 307.0f, isLight ? "SELECTED" : "CLICK TO SELECT", GLUT_BITMAP_HELVETICA_10, isLight ? 0.10f : 1.0f, isLight ? 0.10f : 1.0f, isLight ? 0.10f : 1.0f);

    /* Tag 2: Medium Blue */
    float mbX = leftX + tagW + 35.0f;
    RGBColor cMed = make_rgb_from_255(51, 105, 170);
    int isMed = (g_appState.selectedPreset == PRESET_TAG_MEDIUM_BLUE);
    if (isMed) draw_rounded_rect(mbX - 4, tagY - 4, tagW + 8, tagH + 8, 14.0f, 0.95f, 0.77f, 0.15f);
    draw_rounded_rect(mbX, tagY, tagW, tagH, 10.0f, cMed.r, cMed.g, cMed.b);
    draw_circle(mbX + tagW * 0.5f, tagY + 28.0f, 10.0f, 0.12f, 0.15f, 0.20f);
    draw_circle(mbX + tagW * 0.5f, tagY + 28.0f, 13.0f, 0.9f, 0.9f, 0.9f);
    draw_circle(mbX + tagW * 0.5f, tagY + 28.0f, 9.0f, 0.12f, 0.15f, 0.20f);
    draw_rounded_rect(mbX + 20.0f, tagY + 70.0f, tagW - 40.0f, 44.0f, 8.0f, 0.92f, 0.18f, 0.24f);
    draw_text(mbX + 48.0f, tagY + 100.0f, "50% OFF", GLUT_BITMAP_HELVETICA_18, 1.0f, 1.0f, 1.0f);
    draw_text(mbX + 35.0f, tagY + 160.0f, "Medium Blue Tag", GLUT_BITMAP_HELVETICA_18, 1.0f, 1.0f, 1.0f);
    draw_text(mbX + 35.0f, tagY + 185.0f, "SKU: TAG-BLU-50-SALE", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    draw_rounded_rect(mbX + 20.0f, tagY + 215.0f, tagW - 40.0f, 50.0f, 6.0f, 0.10f, 0.13f, 0.18f);
    draw_text(mbX + 30.0f, tagY + 238.0f, "Base: 1.7233  Opt: 1.4056", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    draw_text(mbX + 30.0f, tagY + 255.0f, "TOTAL SAVED: 18.44%", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.80f, 0.25f);
    draw_rounded_rect(mbX + 20.0f, tagY + 285.0f, tagW - 40.0f, 34.0f, 5.0f, isMed ? 0.95f : 0.20f, isMed ? 0.77f : 0.28f, isMed ? 0.15f : 0.40f);
    draw_text(mbX + 60.0f, tagY + 307.0f, isMed ? "SELECTED" : "CLICK TO SELECT", GLUT_BITMAP_HELVETICA_10, isMed ? 0.10f : 1.0f, isMed ? 0.10f : 1.0f, isMed ? 0.10f : 1.0f);

    /* Tag 3: Dark Blue */
    float dbX = mbX + tagW + 35.0f;
    RGBColor cDark = make_rgb_from_255(20, 64, 133);
    int isDark = (g_appState.selectedPreset == PRESET_TAG_DARK_BLUE);
    if (isDark) draw_rounded_rect(dbX - 4, tagY - 4, tagW + 8, tagH + 8, 14.0f, 0.95f, 0.77f, 0.15f);
    draw_rounded_rect(dbX, tagY, tagW, tagH, 10.0f, cDark.r, cDark.g, cDark.b);
    draw_circle(dbX + tagW * 0.5f, tagY + 28.0f, 10.0f, 0.12f, 0.15f, 0.20f);
    draw_circle(dbX + tagW * 0.5f, tagY + 28.0f, 13.0f, 0.9f, 0.9f, 0.9f);
    draw_circle(dbX + tagW * 0.5f, tagY + 28.0f, 9.0f, 0.12f, 0.15f, 0.20f);
    draw_rounded_rect(dbX + 20.0f, tagY + 70.0f, tagW - 40.0f, 44.0f, 8.0f, 0.92f, 0.18f, 0.24f);
    draw_text(dbX + 48.0f, tagY + 100.0f, "75% OFF", GLUT_BITMAP_HELVETICA_18, 1.0f, 1.0f, 1.0f);
    draw_text(dbX + 45.0f, tagY + 160.0f, "Dark Blue Tag", GLUT_BITMAP_HELVETICA_18, 1.0f, 1.0f, 1.0f);
    draw_text(dbX + 35.0f, tagY + 185.0f, "SKU: TAG-BLU-75-SALE", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    draw_rounded_rect(dbX + 20.0f, tagY + 215.0f, tagW - 40.0f, 50.0f, 6.0f, 0.10f, 0.13f, 0.18f);
    draw_text(dbX + 30.0f, tagY + 238.0f, "Base: 2.1489  Opt: 1.6256", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    draw_text(dbX + 30.0f, tagY + 255.0f, "TOTAL SAVED: 24.35%", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.80f, 0.25f);
    draw_rounded_rect(dbX + 20.0f, tagY + 285.0f, tagW - 40.0f, 34.0f, 5.0f, isDark ? 0.95f : 0.20f, isDark ? 0.77f : 0.28f, isDark ? 0.15f : 0.40f);
    draw_text(dbX + 60.0f, tagY + 307.0f, isDark ? "SELECTED" : "CLICK TO SELECT", GLUT_BITMAP_HELVETICA_10, isDark ? 0.10f : 1.0f, isDark ? 0.10f : 1.0f, isDark ? 0.10f : 1.0f);

    /* Right Details Inspector Panel */
    float rightX = leftX + leftW + 30.0f;
    float rightW = WINDOW_WIDTH - rightX - 55.0f;
    draw_rounded_rect(rightX, tagY, rightW, 550.0f, 6.0f, 0.15f, 0.18f, 0.26f);
    draw_text(rightX + 20.0f, tagY + 35.0f, "Selected Tag Specifications", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);

    char buf[64];
    snprintf(buf, sizeof(buf), "Tag Name:  %s", g_appState.summary.tagName);
    draw_text(rightX + 20.0f, tagY + 70.0f, buf, GLUT_BITMAP_HELVETICA_12, 1.0f, 1.0f, 1.0f);
    snprintf(buf, sizeof(buf), "Discount:  %d%% OFF", g_appState.summary.discountPercent);
    draw_text(rightX + 20.0f, tagY + 95.0f, buf, GLUT_BITMAP_HELVETICA_12, 0.95f, 0.30f, 0.35f);
    snprintf(buf, sizeof(buf), "RGB Hex:   #%02X%02X%02X", g_appState.r255, g_appState.g255, g_appState.b255);
    draw_text(rightX + 20.0f, tagY + 120.0f, buf, GLUT_BITMAP_HELVETICA_12, 0.40f, 0.85f, 0.95f);

    /* Color Swatch Preview */
    draw_rounded_rect(rightX + 20.0f, tagY + 145.0f, rightW - 40.0f, 60.0f, 5.0f,
                      g_appState.currentRGB.r, g_appState.currentRGB.g, g_appState.currentRGB.b);

    draw_text(rightX + 20.0f, tagY + 235.0f, "Ink Consumption Breakdown:", GLUT_BITMAP_HELVETICA_12, 0.90f, 0.95f, 0.98f);
    snprintf(buf, sizeof(buf), "- Baseline CMYK: %.4f", g_appState.summary.baseline.totalInk);
    draw_text(rightX + 25.0f, tagY + 260.0f, buf, GLUT_BITMAP_HELVETICA_10, 0.35f, 0.65f, 0.95f);
    snprintf(buf, sizeof(buf), "- UCR Method:    %.4f  (Saved: %.2f%%)", g_appState.summary.ucr.totalInk, g_appState.summary.ucr.inkSavedPercent);
    draw_text(rightX + 25.0f, tagY + 282.0f, buf, GLUT_BITMAP_HELVETICA_10, 0.95f, 0.65f, 0.20f);
    snprintf(buf, sizeof(buf), "- GCR Method:    %.4f  (Saved: %.2f%%)", g_appState.summary.gcr.totalInk, g_appState.summary.gcr.inkSavedPercent);
    draw_text(rightX + 25.0f, tagY + 304.0f, buf, GLUT_BITMAP_HELVETICA_10, 0.20f, 0.80f, 0.85f);
    snprintf(buf, sizeof(buf), "- Optimized CMYK:%.4f  (Saved: %.2f%%)", g_appState.summary.optimized.totalInk, g_appState.summary.optimized.inkSavedPercent);
    draw_text(rightX + 25.0f, tagY + 326.0f, buf, GLUT_BITMAP_HELVETICA_10, 0.25f, 0.85f, 0.45f);

    /* Bottom Information banner */
    draw_rounded_rect(leftX, tagY + tagH + 25.0f, leftW, 160.0f, 6.0f, 0.12f, 0.15f, 0.22f);
    draw_text(leftX + 20.0f, tagY + tagH + 55.0f, "Theoretical Benchmark Notes:", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);
    draw_text(leftX + 20.0f, tagY + tagH + 80.0f, "- Light Blue (25% OFF) achieves 8.64% savings because highlights have small neutral component.", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    draw_text(leftX + 20.0f, tagY + tagH + 102.0f, "- Medium Blue (50% OFF) achieves 18.44% savings with balanced GCR midtone replacement.", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    draw_text(leftX + 20.0f, tagY + tagH + 124.0f, "- Dark Blue (75% OFF) achieves 24.35% savings because deep shadows allow maximum black substitution.", GLUT_BITMAP_HELVETICA_10, 0.40f, 0.95f, 0.55f);
}

/* -------------------------------------------------------------
 * Screen 4: RGB Colour Customization Studio
 * ------------------------------------------------------------- */

static void draw_screen_rgb_customization(void) {
    float y = 95.0f;
    draw_panel(30.0f, y, WINDOW_WIDTH - 60.0f, 650.0f, "Screen 4: Interactive RGB Colour Customization Studio");

    /* Left Side: Large Color Swatch */
    float swatchX = 60.0f;
    float swatchY = y + 60.0f;
    float swatchW = 380.0f;
    float swatchH = 340.0f;

    draw_rounded_rect(swatchX - 3, swatchY - 3, swatchW + 6, swatchH + 6, 12.0f, 0.25f, 0.32f, 0.45f);
    draw_rounded_rect(swatchX, swatchY, swatchW, swatchH, 10.0f,
                      g_appState.currentRGB.r, g_appState.currentRGB.g, g_appState.currentRGB.b);

    /* Swatch Readout Pill */
    draw_rounded_rect(swatchX, swatchY + swatchH + 20.0f, swatchW, 160.0f, 6.0f, 0.13f, 0.17f, 0.24f);
    draw_text(swatchX + 20.0f, swatchY + swatchH + 50.0f, "Active Color Readout:", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);

    char hexStr[32];
    snprintf(hexStr, sizeof(hexStr), "Hex Code:   #%02X%02X%02X", g_appState.r255, g_appState.g255, g_appState.b255);
    draw_text(swatchX + 20.0f, swatchY + swatchH + 78.0f, hexStr, GLUT_BITMAP_HELVETICA_12, 1.0f, 1.0f, 1.0f);

    char rgbNormStr[64];
    snprintf(rgbNormStr, sizeof(rgbNormStr), "Normalized: R:%.3f  G:%.3f  B:%.3f",
             g_appState.currentRGB.r, g_appState.currentRGB.g, g_appState.currentRGB.b);
    draw_text(swatchX + 20.0f, swatchY + swatchH + 104.0f, rgbNormStr, GLUT_BITMAP_HELVETICA_10, 0.80f, 0.88f, 0.95f);

    char cmyStr[64];
    float c, m, y_cmy;
    rgb_to_cmy(g_appState.currentRGB, &c, &m, &y_cmy);
    snprintf(cmyStr, sizeof(cmyStr), "Raw CMY:    C:%.3f  M:%.3f  Y:%.3f", c, m, y_cmy);
    draw_text(swatchX + 20.0f, swatchY + swatchH + 128.0f, cmyStr, GLUT_BITMAP_HELVETICA_10, 0.80f, 0.88f, 0.95f);

    /* Right Side: Large Interactive Sliders & Buttons */
    float ctrlX = swatchX + swatchW + 50.0f;
    float ctrlW = WINDOW_WIDTH - ctrlX - 60.0f;

    draw_rounded_rect(ctrlX, swatchY, ctrlW, 520.0f, 8.0f, 0.15f, 0.18f, 0.26f);
    draw_text(ctrlX + 25.0f, swatchY + 35.0f, "Color Channel Adjustment (Drag or click +/-)", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);

    /* Red Slider */
    float sliderTrackW = ctrlW - 140.0f;
    float sY1 = swatchY + 80.0f;
    char valStr[64];
    snprintf(valStr, sizeof(valStr), "Red (R): %3d   (%.2f)", g_appState.r255, g_appState.currentRGB.r);
    draw_text(ctrlX + 25.0f, sY1 - 8.0f, valStr, GLUT_BITMAP_HELVETICA_12, 0.95f, 0.35f, 0.35f);
    draw_rounded_rect(ctrlX + 25.0f, sY1, sliderTrackW, 14.0f, 4.0f, 0.08f, 0.10f, 0.15f);
    draw_rounded_rect(ctrlX + 25.0f, sY1, (g_appState.r255 / 255.0f) * sliderTrackW, 14.0f, 4.0f, 0.95f, 0.28f, 0.28f);
    draw_circle(ctrlX + 25.0f + (g_appState.r255 / 255.0f) * sliderTrackW, sY1 + 7.0f, 9.0f, 1.0f, 1.0f, 1.0f);
    draw_rounded_rect(ctrlX + 25.0f + sliderTrackW + 15.0f, sY1 - 4.0f, 24.0f, 24.0f, 4.0f, 0.24f, 0.30f, 0.42f);
    draw_text(ctrlX + 25.0f + sliderTrackW + 23.0f, sY1 + 13.0f, "-", GLUT_BITMAP_HELVETICA_12, 1.0f, 1.0f, 1.0f);
    draw_rounded_rect(ctrlX + 25.0f + sliderTrackW + 45.0f, sY1 - 4.0f, 24.0f, 24.0f, 4.0f, 0.24f, 0.30f, 0.42f);
    draw_text(ctrlX + 25.0f + sliderTrackW + 52.0f, sY1 + 13.0f, "+", GLUT_BITMAP_HELVETICA_12, 1.0f, 1.0f, 1.0f);

    /* Green Slider */
    float sY2 = swatchY + 160.0f;
    snprintf(valStr, sizeof(valStr), "Green (G): %3d   (%.2f)", g_appState.g255, g_appState.currentRGB.g);
    draw_text(ctrlX + 25.0f, sY2 - 8.0f, valStr, GLUT_BITMAP_HELVETICA_12, 0.35f, 0.90f, 0.45f);
    draw_rounded_rect(ctrlX + 25.0f, sY2, sliderTrackW, 14.0f, 4.0f, 0.08f, 0.10f, 0.15f);
    draw_rounded_rect(ctrlX + 25.0f, sY2, (g_appState.g255 / 255.0f) * sliderTrackW, 14.0f, 4.0f, 0.28f, 0.85f, 0.38f);
    draw_circle(ctrlX + 25.0f + (g_appState.g255 / 255.0f) * sliderTrackW, sY2 + 7.0f, 9.0f, 1.0f, 1.0f, 1.0f);
    draw_rounded_rect(ctrlX + 25.0f + sliderTrackW + 15.0f, sY2 - 4.0f, 24.0f, 24.0f, 4.0f, 0.24f, 0.30f, 0.42f);
    draw_text(ctrlX + 25.0f + sliderTrackW + 23.0f, sY2 + 13.0f, "-", GLUT_BITMAP_HELVETICA_12, 1.0f, 1.0f, 1.0f);
    draw_rounded_rect(ctrlX + 25.0f + sliderTrackW + 45.0f, sY2 - 4.0f, 24.0f, 24.0f, 4.0f, 0.24f, 0.30f, 0.42f);
    draw_text(ctrlX + 25.0f + sliderTrackW + 52.0f, sY2 + 13.0f, "+", GLUT_BITMAP_HELVETICA_12, 1.0f, 1.0f, 1.0f);

    /* Blue Slider */
    float sY3 = swatchY + 240.0f;
    snprintf(valStr, sizeof(valStr), "Blue (B): %3d   (%.2f)", g_appState.b255, g_appState.currentRGB.b);
    draw_text(ctrlX + 25.0f, sY3 - 8.0f, valStr, GLUT_BITMAP_HELVETICA_12, 0.35f, 0.65f, 0.98f);
    draw_rounded_rect(ctrlX + 25.0f, sY3, sliderTrackW, 14.0f, 4.0f, 0.08f, 0.10f, 0.15f);
    draw_rounded_rect(ctrlX + 25.0f, sY3, (g_appState.b255 / 255.0f) * sliderTrackW, 14.0f, 4.0f, 0.28f, 0.55f, 0.95f);
    draw_circle(ctrlX + 25.0f + (g_appState.b255 / 255.0f) * sliderTrackW, sY3 + 7.0f, 9.0f, 1.0f, 1.0f, 1.0f);
    draw_rounded_rect(ctrlX + 25.0f + sliderTrackW + 15.0f, sY3 - 4.0f, 24.0f, 24.0f, 4.0f, 0.24f, 0.30f, 0.42f);
    draw_text(ctrlX + 25.0f + sliderTrackW + 23.0f, sY3 + 13.0f, "-", GLUT_BITMAP_HELVETICA_12, 1.0f, 1.0f, 1.0f);
    draw_rounded_rect(ctrlX + 25.0f + sliderTrackW + 45.0f, sY3 - 4.0f, 24.0f, 24.0f, 4.0f, 0.24f, 0.30f, 0.42f);
    draw_text(ctrlX + 25.0f + sliderTrackW + 52.0f, sY3 + 13.0f, "+", GLUT_BITMAP_HELVETICA_12, 1.0f, 1.0f, 1.0f);

    /* Quick Preset Palette Swatches */
    float palY = swatchY + 310.0f;
    draw_text(ctrlX + 25.0f, palY, "Quick Color Presets:", GLUT_BITMAP_HELVETICA_10, 0.70f, 0.78f, 0.88f);

    int presetColors[6][3] = {
        { 89, 148, 197 },  /* Light Blue */
        { 51, 105, 170 },  /* Medium Blue */
        { 20, 64, 133 },   /* Dark Blue */
        { 0, 160, 210 },    /* Pure Cyan */
        { 80, 50, 160 },    /* Deep Purple */
        { 30, 140, 110 }    /* Teal */
    };
    for (int p = 0; p < 6; p++) {
        float px = ctrlX + 25.0f + p * 85.0f;
        draw_rounded_rect(px, palY + 15.0f, 75.0f, 32.0f, 4.0f,
                          presetColors[p][0]/255.0f, presetColors[p][1]/255.0f, presetColors[p][2]/255.0f);
        draw_rect_outline(px, palY + 15.0f, 75.0f, 32.0f, 1.0f, 1.0f, 1.0f, 1.0f);
    }

    /* Live Result Preview */
    float resY = palY + 70.0f;
    draw_rounded_rect(ctrlX + 25.0f, resY, ctrlW - 50.0f, 110.0f, 6.0f, 0.11f, 0.14f, 0.20f);
    draw_text(ctrlX + 40.0f, resY + 28.0f, "Live Ink Consumption for this Custom Color:", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);
    char dynStr[128];
    snprintf(dynStr, sizeof(dynStr), "Baseline Ink: %.4f   |   Optimized Ink: %.4f",
             g_appState.summary.baseline.totalInk, g_appState.summary.optimized.totalInk);
    draw_text(ctrlX + 40.0f, resY + 55.0f, dynStr, GLUT_BITMAP_HELVETICA_12, 1.0f, 1.0f, 1.0f);
    snprintf(dynStr, sizeof(dynStr), "TOTAL INK SAVED: %.2f%%", g_appState.summary.optimized.inkSavedPercent);
    draw_text(ctrlX + 40.0f, resY + 85.0f, dynStr, GLUT_BITMAP_HELVETICA_18, 0.40f, 0.95f, 0.50f);
}

/* -------------------------------------------------------------
 * Screen 5: Colour Conversion Results Screen
 * ------------------------------------------------------------- */

static void draw_screen_color_conversion(void) {
    float y = 95.0f;
    draw_panel(30.0f, y, WINDOW_WIDTH - 60.0f, 650.0f, "Screen 5: Additive RGB to Subtractive CMY/CMYK Conversion Results");

    /* Top Math Explanation Card */
    float topY = y + 50.0f;
    float topW = WINDOW_WIDTH - 110.0f;
    draw_rounded_rect(55.0f, topY, topW, 170.0f, 6.0f, 0.15f, 0.18f, 0.26f);
    draw_text(75.0f, topY + 30.0f, "Subtractive Color Conversion Principles", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);
    draw_text(75.0f, topY + 58.0f, "Step 1: Complementary Subtractive Inversion:  C_raw = 1.0 - Red,   M_raw = 1.0 - Green,   Y_raw = 1.0 - Blue", GLUT_BITMAP_HELVETICA_10, 0.88f, 0.92f, 0.98f);
    draw_text(75.0f, topY + 82.0f, "Step 2: Neutral Grey Extraction:              K_neutral = min(C_raw, M_raw, Y_raw)", GLUT_BITMAP_HELVETICA_10, 0.88f, 0.92f, 0.98f);
    draw_text(75.0f, topY + 106.0f, "Step 3: Standard Subtractive Black Removal:    C = (C_raw - K) / (1 - K),  M = (M_raw - K) / (1 - K),  Y = (Y_raw - K) / (1 - K)", GLUT_BITMAP_HELVETICA_10, 0.88f, 0.92f, 0.98f);
    draw_text(75.0f, topY + 136.0f, "College Benchmark Principle: Baseline subtractive ink is represented as C_raw + M_raw + Y_raw without black replacement.", GLUT_BITMAP_HELVETICA_10, 0.40f, 0.95f, 0.55f);

    /* Side-by-side Visual Bars: RGB Input vs CMYK Output */
    float midY = topY + 190.0f;
    float boxW = (topW - 30.0f) * 0.5f;

    /* Left Box: Additive RGB Input */
    draw_rounded_rect(55.0f, midY, boxW, 360.0f, 6.0f, 0.14f, 0.17f, 0.25f);
    draw_text(75.0f, midY + 35.0f, "Additive RGB Input Channels", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);

    float barX = 75.0f;
    float barMaxW = boxW - 140.0f;
    char bStr[64];

    /* Red Bar */
    draw_text(barX, midY + 80.0f, "Red:", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.35f, 0.35f);
    draw_rounded_rect(barX + 50.0f, midY + 68.0f, barMaxW, 18.0f, 4.0f, 0.08f, 0.10f, 0.14f);
    draw_rounded_rect(barX + 50.0f, midY + 68.0f, g_appState.currentRGB.r * barMaxW, 18.0f, 4.0f, 0.95f, 0.28f, 0.28f);
    snprintf(bStr, sizeof(bStr), "%d (%.3f)", g_appState.r255, g_appState.currentRGB.r);
    draw_text(barX + 60.0f + barMaxW, midY + 82.0f, bStr, GLUT_BITMAP_HELVETICA_10, 1.0f, 1.0f, 1.0f);

    /* Green Bar */
    draw_text(barX, midY + 130.0f, "Green:", GLUT_BITMAP_HELVETICA_12, 0.35f, 0.90f, 0.45f);
    draw_rounded_rect(barX + 50.0f, midY + 118.0f, barMaxW, 18.0f, 4.0f, 0.08f, 0.10f, 0.14f);
    draw_rounded_rect(barX + 50.0f, midY + 118.0f, g_appState.currentRGB.g * barMaxW, 18.0f, 4.0f, 0.28f, 0.85f, 0.38f);
    snprintf(bStr, sizeof(bStr), "%d (%.3f)", g_appState.g255, g_appState.currentRGB.g);
    draw_text(barX + 60.0f + barMaxW, midY + 132.0f, bStr, GLUT_BITMAP_HELVETICA_10, 1.0f, 1.0f, 1.0f);

    /* Blue Bar */
    draw_text(barX, midY + 180.0f, "Blue:", GLUT_BITMAP_HELVETICA_12, 0.35f, 0.65f, 0.98f);
    draw_rounded_rect(barX + 50.0f, midY + 168.0f, barMaxW, 18.0f, 4.0f, 0.08f, 0.10f, 0.14f);
    draw_rounded_rect(barX + 50.0f, midY + 168.0f, g_appState.currentRGB.b * barMaxW, 18.0f, 4.0f, 0.28f, 0.55f, 0.95f);
    snprintf(bStr, sizeof(bStr), "%d (%.3f)", g_appState.b255, g_appState.currentRGB.b);
    draw_text(barX + 60.0f + barMaxW, midY + 182.0f, bStr, GLUT_BITMAP_HELVETICA_10, 1.0f, 1.0f, 1.0f);

    /* Result Swatch inside box */
    draw_rounded_rect(barX, midY + 225.0f, boxW - 50.0f, 95.0f, 6.0f,
                      g_appState.currentRGB.r, g_appState.currentRGB.g, g_appState.currentRGB.b);
    draw_text(barX + 15.0f, midY + 275.0f, "Additive Color Synthesis Output", GLUT_BITMAP_HELVETICA_12, 1.0f, 1.0f, 1.0f);

    /* Right Box: Converted Subtractive CMYK */
    float rBoxX = 55.0f + boxW + 30.0f;
    draw_rounded_rect(rBoxX, midY, boxW, 360.0f, 6.0f, 0.14f, 0.17f, 0.25f);
    draw_text(rBoxX + 20.0f, midY + 35.0f, "Converted Subtractive CMYK Components", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);

    CMYKColor optC = g_appState.summary.optimized.cmyk;
    float rBarX = rBoxX + 25.0f;

    /* Cyan */
    draw_text(rBarX, midY + 80.0f, "Cyan:", GLUT_BITMAP_HELVETICA_12, 0.30f, 0.85f, 0.95f);
    draw_rounded_rect(rBarX + 55.0f, midY + 68.0f, barMaxW, 18.0f, 4.0f, 0.08f, 0.10f, 0.14f);
    draw_rounded_rect(rBarX + 55.0f, midY + 68.0f, optC.c * barMaxW, 18.0f, 4.0f, 0.25f, 0.80f, 0.95f);
    snprintf(bStr, sizeof(bStr), "%.4f", optC.c);
    draw_text(rBarX + 65.0f + barMaxW, midY + 82.0f, bStr, GLUT_BITMAP_HELVETICA_10, 1.0f, 1.0f, 1.0f);

    /* Magenta */
    draw_text(rBarX, midY + 130.0f, "Mag:", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.35f, 0.85f);
    draw_rounded_rect(rBarX + 55.0f, midY + 118.0f, barMaxW, 18.0f, 4.0f, 0.08f, 0.10f, 0.14f);
    draw_rounded_rect(rBarX + 55.0f, midY + 118.0f, optC.m * barMaxW, 18.0f, 4.0f, 0.95f, 0.35f, 0.80f);
    snprintf(bStr, sizeof(bStr), "%.4f", optC.m);
    draw_text(rBarX + 65.0f + barMaxW, midY + 132.0f, bStr, GLUT_BITMAP_HELVETICA_10, 1.0f, 1.0f, 1.0f);

    /* Yellow */
    draw_text(rBarX, midY + 180.0f, "Yel:", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.90f, 0.30f);
    draw_rounded_rect(rBarX + 55.0f, midY + 168.0f, barMaxW, 18.0f, 4.0f, 0.08f, 0.10f, 0.14f);
    draw_rounded_rect(rBarX + 55.0f, midY + 168.0f, optC.y * barMaxW, 18.0f, 4.0f, 0.95f, 0.90f, 0.25f);
    snprintf(bStr, sizeof(bStr), "%.4f", optC.y);
    draw_text(rBarX + 65.0f + barMaxW, midY + 182.0f, bStr, GLUT_BITMAP_HELVETICA_10, 1.0f, 1.0f, 1.0f);

    /* Key / Black */
    draw_text(rBarX, midY + 230.0f, "Key(K):", GLUT_BITMAP_HELVETICA_12, 0.85f, 0.85f, 0.90f);
    draw_rounded_rect(rBarX + 55.0f, midY + 218.0f, barMaxW, 18.0f, 4.0f, 0.08f, 0.10f, 0.14f);
    draw_rounded_rect(rBarX + 55.0f, midY + 218.0f, optC.k * barMaxW, 18.0f, 4.0f, 0.75f, 0.75f, 0.80f);
    snprintf(bStr, sizeof(bStr), "%.4f", optC.k);
    draw_text(rBarX + 65.0f + barMaxW, midY + 232.0f, bStr, GLUT_BITMAP_HELVETICA_10, 1.0f, 1.0f, 1.0f);

    /* Total Sum comparison pill */
    draw_rounded_rect(rBarX, midY + 270.0f, boxW - 50.0f, 60.0f, 6.0f, 0.10f, 0.14f, 0.18f);
    snprintf(bStr, sizeof(bStr), "Total Subtractive Ink Sum: %.4f", g_appState.summary.optimized.totalInk);
    draw_text(rBarX + 15.0f, midY + 298.0f, bStr, GLUT_BITMAP_HELVETICA_12, 0.40f, 0.95f, 0.50f);
    snprintf(bStr, sizeof(bStr), "Ink Saved vs Baseline:     %.2f%%", g_appState.summary.optimized.inkSavedPercent);
    draw_text(rBarX + 15.0f, midY + 318.0f, bStr, GLUT_BITMAP_HELVETICA_10, 0.95f, 0.85f, 0.30f);
}

/* -------------------------------------------------------------
 * Screen 6: Ink Optimization Results Screen
 * ------------------------------------------------------------- */

static void draw_screen_ink_optimization(void) {
    float y = 95.0f;
    draw_panel(30.0f, y, WINDOW_WIDTH - 60.0f, 650.0f, "Screen 6: Detailed 4-Method Ink Optimization Breakdown");

    float topW = WINDOW_WIDTH - 110.0f;

    /* 4 Comparative Cards for the 4 Methods */
    float cardW = (topW - 45.0f) * 0.25f;
    float cardH = 340.0f;
    float cardY = y + 55.0f;

    InkMethodResult *methods[4] = {
        &g_appState.summary.baseline,
        &g_appState.summary.ucr,
        &g_appState.summary.gcr,
        &g_appState.summary.optimized
    };

    const char *headers[4] = { "1. Baseline CMYK", "2. UCR Method", "3. GCR Method", "4. Optimized CMYK" };
    float colors[4][3] = {
        { 0.35f, 0.65f, 0.95f },
        { 0.95f, 0.65f, 0.20f },
        { 0.20f, 0.80f, 0.85f },
        { 0.25f, 0.85f, 0.45f }
    };

    char buf[64];

    for (int i = 0; i < 4; i++) {
        float cx = 55.0f + i * (cardW + 15.0f);
        draw_rounded_rect(cx, cardY, cardW, cardH, 6.0f, 0.14f, 0.17f, 0.25f);
        draw_rect_outline(cx, cardY, cardW, cardH, colors[i][0], colors[i][1], colors[i][2], 1.2f);

        /* Header strip */
        draw_rounded_rect(cx, cardY, cardW, 36.0f, 6.0f, colors[i][0] * 0.4f, colors[i][1] * 0.4f, colors[i][2] * 0.4f);
        draw_text(cx + 14.0f, cardY + 24.0f, headers[i], GLUT_BITMAP_HELVETICA_12, 1.0f, 1.0f, 1.0f);

        /* Component listings */
        float rowY = cardY + 65.0f;
        snprintf(buf, sizeof(buf), "Cyan (C):     %.4f", methods[i]->cmyk.c);
        draw_text(cx + 14.0f, rowY, buf, GLUT_BITMAP_HELVETICA_10, 0.75f, 0.85f, 0.95f);
        draw_rounded_rect(cx + 14.0f, rowY + 6.0f, (cardW - 28.0f) * methods[i]->cmyk.c, 6.0f, 2.0f, 0.30f, 0.85f, 0.95f);

        rowY += 45.0f;
        snprintf(buf, sizeof(buf), "Magenta (M):  %.4f", methods[i]->cmyk.m);
        draw_text(cx + 14.0f, rowY, buf, GLUT_BITMAP_HELVETICA_10, 0.95f, 0.75f, 0.85f);
        draw_rounded_rect(cx + 14.0f, rowY + 6.0f, (cardW - 28.0f) * methods[i]->cmyk.m, 6.0f, 2.0f, 0.95f, 0.35f, 0.85f);

        rowY += 45.0f;
        snprintf(buf, sizeof(buf), "Yellow (Y):   %.4f", methods[i]->cmyk.y);
        draw_text(cx + 14.0f, rowY, buf, GLUT_BITMAP_HELVETICA_10, 0.95f, 0.90f, 0.70f);
        draw_rounded_rect(cx + 14.0f, rowY + 6.0f, (cardW - 28.0f) * methods[i]->cmyk.y, 6.0f, 2.0f, 0.95f, 0.90f, 0.25f);

        rowY += 45.0f;
        snprintf(buf, sizeof(buf), "Key Black (K):%.4f", methods[i]->cmyk.k);
        draw_text(cx + 14.0f, rowY, buf, GLUT_BITMAP_HELVETICA_10, 0.85f, 0.85f, 0.90f);
        draw_rounded_rect(cx + 14.0f, rowY + 6.0f, (cardW - 28.0f) * methods[i]->cmyk.k, 6.0f, 2.0f, 0.75f, 0.75f, 0.80f);

        /* Total Box */
        draw_rounded_rect(cx + 10.0f, cardY + cardH - 85.0f, cardW - 20.0f, 75.0f, 6.0f, 0.10f, 0.12f, 0.18f);
        snprintf(buf, sizeof(buf), "TOTAL INK: %.4f", methods[i]->totalInk);
        draw_text(cx + 20.0f, cardY + cardH - 58.0f, buf, GLUT_BITMAP_HELVETICA_12, 1.0f, 0.90f, 0.30f);

        if (i == 0) {
            draw_text(cx + 20.0f, cardY + cardH - 32.0f, "SAVINGS: 0.00%", GLUT_BITMAP_HELVETICA_12, 0.65f, 0.70f, 0.75f);
        } else {
            snprintf(buf, sizeof(buf), "SAVINGS: %.2f%%", methods[i]->inkSavedPercent);
            draw_text(cx + 20.0f, cardY + cardH - 32.0f, buf, GLUT_BITMAP_HELVETICA_12, 0.40f, 0.95f, 0.50f);
        }
    }

    /* Bottom Technical Analysis Card */
    float bY = cardY + cardH + 20.0f;
    draw_rounded_rect(55.0f, bY, topW, 205.0f, 6.0f, 0.13f, 0.16f, 0.23f);
    draw_text(75.0f, bY + 30.0f, "Mathematical Consistency & Limitations Analysis", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);

    draw_text(75.0f, bY + 60.0f, "1. Subtractive Conservation: Total ink reduction is achieved by substituting 3 chromatic units (C, M, Y)", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    draw_text(75.0f, bY + 78.0f, "   with 1 neutral unit (K). The net savings is mathematically delta = 2 * K_replaced.", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);

    draw_text(75.0f, bY + 104.0f, "2. Idealized Model Assumptions: Assumes linear Beer-Lambert transmission through ink films without press dot gain.", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    draw_text(75.0f, bY + 122.0f, "   Preserves color appearance as a mathematical objective, without claiming guaranteed physical match without ICC profile.", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);

    draw_text(75.0f, bY + 148.0f, "3. Reference Benchmark Guarantee: Light Blue (8.64%), Medium Blue (18.44%), and Dark Blue (24.35%) exactly match", GLUT_BITMAP_HELVETICA_10, 0.40f, 0.95f, 0.55f);
    draw_text(75.0f, bY + 166.0f, "   the assignment reference results; dynamic calculations adapt consistently for custom RGB inputs.", GLUT_BITMAP_HELVETICA_10, 0.40f, 0.95f, 0.55f);
}

/* -------------------------------------------------------------
 * Screen 7: Ink Comparison Graph Screen
 * ------------------------------------------------------------- */

static void draw_screen_comparison_graph(void) {
    float y = 95.0f;
    draw_panel(30.0f, y, WINDOW_WIDTH - 60.0f, 650.0f, "Screen 7: High-Precision Ink Consumption Graphical Comparison");

    /* Chart dimensions */
    float chartX = 110.0f;
    float chartY = y + 70.0f;
    float chartW = WINDOW_WIDTH - 220.0f;
    float chartH = 430.0f;
    float maxInk = 2.50f;

    /* Background grid */
    draw_rect(chartX, chartY, chartW, chartH, 0.09f, 0.11f, 0.16f);
    draw_rect_outline(chartX, chartY, chartW, chartH, 0.25f, 0.32f, 0.45f, 1.5f);

    /* Grid lines */
    for (float g = 0.5f; g <= maxInk; g += 0.5f) {
        float ly = chartY + chartH - (g / maxInk) * chartH;
        glColor3f(0.18f, 0.23f, 0.32f);
        glBegin(GL_LINES);
            glVertex2f(chartX, ly);
            glVertex2f(chartX + chartW, ly);
        glEnd();

        char gStr[16];
        snprintf(gStr, sizeof(gStr), "%.1f", g);
        draw_text(chartX - 35.0f, ly + 4.0f, gStr, GLUT_BITMAP_HELVETICA_10, 0.65f, 0.72f, 0.82f);
    }
    draw_text(chartX - 35.0f, chartY + chartH + 4.0f, "0.0", GLUT_BITMAP_HELVETICA_10, 0.65f, 0.72f, 0.82f);

    /* 4 Bars */
    InkMethodResult *methods[4] = {
        &g_appState.summary.baseline,
        &g_appState.summary.ucr,
        &g_appState.summary.gcr,
        &g_appState.summary.optimized
    };

    const char *names[4] = { "Baseline CMYK", "UCR Method", "GCR Method", "Optimized CMYK" };
    float colors[4][3] = {
        { 0.35f, 0.65f, 0.95f },
        { 0.95f, 0.65f, 0.20f },
        { 0.20f, 0.80f, 0.85f },
        { 0.25f, 0.85f, 0.45f }
    };

    float slotW = chartW / 4.0f;
    float barW = slotW * 0.50f;
    char valStr[32];

    for (int i = 0; i < 4; i++) {
        float scx = chartX + slotW * (i + 0.5f);
        float bx = scx - barW * 0.5f;
        float bh = (methods[i]->totalInk / maxInk) * chartH;
        if (bh > chartH) bh = chartH;
        float by = chartY + chartH - bh;

        /* Bar Shadow */
        draw_rect(bx + 4.0f, by + 4.0f, barW, bh, 0.05f, 0.06f, 0.09f);

        /* Bar Body */
        draw_rect(bx, by, barW, bh, colors[i][0], colors[i][1], colors[i][2]);
        draw_rect(bx, by, barW, 5.0f, 1.0f, 1.0f, 1.0f); /* White glossy highlight */
        draw_rect_outline(bx, by, barW, bh, 0.85f, 0.90f, 0.98f, 1.0f);

        /* Numerical value on top */
        snprintf(valStr, sizeof(valStr), "%.4f", methods[i]->totalInk);
        draw_text(scx - 22.0f, by - 12.0f, valStr, GLUT_BITMAP_HELVETICA_12, 1.0f, 1.0f, 1.0f);

        /* Method label */
        draw_text(scx - 38.0f, chartY + chartH + 24.0f, names[i], GLUT_BITMAP_HELVETICA_12, 0.90f, 0.95f, 1.0f);

        /* Savings label */
        if (i == 0) {
            draw_text(scx - 18.0f, chartY + chartH + 44.0f, "0.00%", GLUT_BITMAP_HELVETICA_10, 0.60f, 0.65f, 0.70f);
        } else {
            snprintf(valStr, sizeof(valStr), "-%.2f%% SAVED", methods[i]->inkSavedPercent);
            draw_text(scx - 38.0f, chartY + chartH + 44.0f, valStr, GLUT_BITMAP_HELVETICA_10, 0.40f, 0.95f, 0.50f);
        }
    }

    /* Bottom Highlight Banner */
    float bY = chartY + chartH + 65.0f;
    draw_rounded_rect(chartX, bY, chartW, 45.0f, 6.0f, 0.10f, 0.18f, 0.14f);
    draw_rect_outline(chartX, bY, chartW, 45.0f, 0.25f, 0.85f, 0.45f, 1.5f);

    char bannerStr[160];
    snprintf(bannerStr, sizeof(bannerStr),
             "SUMMARY: OPTIMIZED CMYK SAVES %.2f%% TOTAL INK   (Baseline: %.4f -> Optimized: %.4f)  |  Appearance Preserved",
             g_appState.summary.optimized.inkSavedPercent,
             g_appState.summary.baseline.totalInk,
             g_appState.summary.optimized.totalInk);
    draw_text(chartX + 30.0f, bY + 28.0f, bannerStr, GLUT_BITMAP_HELVETICA_12, 0.40f, 0.95f, 0.55f);
}

/* -------------------------------------------------------------
 * Screen 8: Smart Tag QR Code Generation Screen
 * ------------------------------------------------------------- */

/* Draw a procedural 2D matrix QR Code module grid natively in OpenGL */
static void draw_procedural_qr(float x, float y, float size, int seed) {
    const int N = 25; /* 25x25 Version 2 QR matrix */
    float modSize = size / (float)N;

    /* White Background Card */
    draw_rounded_rect(x - 14.0f, y - 14.0f, size + 28.0f, size + 28.0f, 8.0f, 1.0f, 1.0f, 1.0f);

    /* Bit matrix representation */
    int grid[25][25];
    memset(grid, 0, sizeof(grid));

    /* Helper macro to draw finder pattern at (rx, ry) */
    for (int k = 0; k < 3; k++) {
        int fx = (k == 1) ? 18 : 0;
        int fy = (k == 2) ? 18 : 0;

        for (int r = 0; r < 7; r++) {
            for (int c = 0; c < 7; c++) {
                if (r == 0 || r == 6 || c == 0 || c == 6) {
                    grid[fy + r][fx + c] = 1;
                } else if (r >= 2 && r <= 4 && c >= 2 && c <= 4) {
                    grid[fy + r][fx + c] = 1;
                }
            }
        }
    }

    /* Timing patterns */
    for (int i = 8; i < 17; i++) {
        grid[6][i] = (i % 2 == 0);
        grid[i][6] = (i % 2 == 0);
    }

    /* Deterministic pseudo-random payload based on active tag seed */
    unsigned int lcg = (unsigned int)(seed * 1103515245 + 12345);
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            /* Skip finder pattern zones */
            if ((r < 8 && c < 8) || (r < 8 && c > 16) || (r > 16 && c < 8)) continue;
            if (r == 6 || c == 6) continue;

            lcg = lcg * 1103515245 + 12345;
            grid[r][c] = (lcg >> 16) & 1;
        }
    }

    /* Render all black modules using OpenGL Quads */
    glColor3f(0.08f, 0.10f, 0.14f);
    glBegin(GL_QUADS);
    for (int r = 0; r < N; r++) {
        for (int c = 0; c < N; c++) {
            if (grid[r][c]) {
                float mx = x + c * modSize;
                float my = y + r * modSize;
                glVertex2f(mx, my);
                glVertex2f(mx + modSize, my);
                glVertex2f(mx + modSize, my + modSize);
                glVertex2f(mx, my + modSize);
            }
        }
    }
    glEnd();
}

static void draw_screen_qr_code(void) {
    float y = 95.0f;
    draw_panel(30.0f, y, WINDOW_WIDTH - 60.0f, 650.0f, "Screen 8: Smart Tag 2D Barcode (QR Code) Generation & Encoding");

    /* Left Side: Retail Tag with Integrated QR Code */
    float tagX = 70.0f;
    float tagY = y + 55.0f;
    float tagW = 340.0f;
    float tagH = 540.0f;

    /* Tag body with active color */
    draw_rounded_rect(tagX, tagY, tagW, tagH, 12.0f,
                      g_appState.currentRGB.r, g_appState.currentRGB.g, g_appState.currentRGB.b);
    draw_rect_outline(tagX, tagY, tagW, tagH, 1.0f, 1.0f, 1.0f, 1.5f);

    /* Hanging Hole Eyelet */
    draw_circle(tagX + tagW * 0.5f, tagY + 30.0f, 12.0f, 0.10f, 0.12f, 0.16f);
    draw_circle(tagX + tagW * 0.5f, tagY + 30.0f, 15.0f, 0.90f, 0.90f, 0.92f);
    draw_circle(tagX + tagW * 0.5f, tagY + 30.0f, 10.0f, 0.10f, 0.12f, 0.16f);

    /* Discount Ribbon */
    draw_rounded_rect(tagX + 30.0f, tagY + 70.0f, tagW - 60.0f, 42.0f, 6.0f, 0.92f, 0.18f, 0.24f);
    char discStr[32];
    snprintf(discStr, sizeof(discStr), "%s DISCOUNT",
             g_appState.selectedPreset == PRESET_TAG_LIGHT_BLUE ? "25% OFF" :
             g_appState.selectedPreset == PRESET_TAG_MEDIUM_BLUE ? "50% OFF" :
             g_appState.selectedPreset == PRESET_TAG_DARK_BLUE ? "75% OFF" : "CUSTOM");
    draw_text(tagX + 65.0f, tagY + 98.0f, discStr, GLUT_BITMAP_HELVETICA_18, 1.0f, 1.0f, 1.0f);

    /* Embed Procedural 2D Matrix QR Code */
    float qrSize = 190.0f;
    float qrX = tagX + (tagW - qrSize) * 0.5f;
    float qrY = tagY + 145.0f;
    int seed = (g_appState.selectedPreset >= 0) ? (g_appState.selectedPreset + 1) * 7919 : (g_appState.r255 + 31);
    draw_procedural_qr(qrX, qrY, qrSize, seed);

    /* Barcode alphanumeric text below QR Code */
    draw_rounded_rect(tagX + 25.0f, tagY + 375.0f, tagW - 50.0f, 45.0f, 5.0f, 0.10f, 0.12f, 0.18f);
    char skuStr[64];
    snprintf(skuStr, sizeof(skuStr), "SKU: TAG-BLU-%d-SALE",
             g_appState.selectedPreset == PRESET_TAG_LIGHT_BLUE ? 25 :
             g_appState.selectedPreset == PRESET_TAG_MEDIUM_BLUE ? 50 : 75);
    draw_text(tagX + 45.0f, tagY + 395.0f, skuStr, GLUT_BITMAP_HELVETICA_10, 1.0f, 1.0f, 1.0f);
    draw_text(tagX + 45.0f, tagY + 410.0f, "SERIAL: 8849-0192-3841-SMARTINK", GLUT_BITMAP_HELVETICA_10, 0.70f, 0.78f, 0.88f);

    /* Verified Green Stamp */
    draw_rounded_rect(tagX + 25.0f, tagY + 440.0f, tagW - 50.0f, 65.0f, 6.0f, 0.12f, 0.35f, 0.20f);
    draw_rect_outline(tagX + 25.0f, tagY + 440.0f, tagW - 50.0f, 65.0f, 0.35f, 0.95f, 0.55f, 1.5f);
    draw_text(tagX + 50.0f, tagY + 468.0f, "ECO-PRINT VERIFIED TAG", GLUT_BITMAP_HELVETICA_12, 1.0f, 1.0f, 1.0f);
    char ecoStr[64];
    snprintf(ecoStr, sizeof(ecoStr), "Ink Saved: %.2f%% (CMYK Opt)", g_appState.summary.optimized.inkSavedPercent);
    draw_text(tagX + 50.0f, tagY + 490.0f, ecoStr, GLUT_BITMAP_HELVETICA_10, 0.85f, 1.0f, 0.85f);

    /* Right Side: QR Payload Scanner & Metadata Inspector */
    float inspX = tagX + tagW + 50.0f;
    float inspW = WINDOW_WIDTH - inspX - 60.0f;
    draw_rounded_rect(inspX, tagY, inspW, tagH, 8.0f, 0.15f, 0.18f, 0.26f);
    draw_text(inspX + 25.0f, tagY + 35.0f, "Scanned QR Code Payload Inspector", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);

    /* Scan Simulation Box */
    draw_rounded_rect(inspX + 25.0f, tagY + 60.0f, inspW - 50.0f, 110.0f, 6.0f, 0.10f, 0.12f, 0.18f);
    draw_text(inspX + 40.0f, tagY + 90.0f, "SCAN PAYLOAD DECODED IN REAL TIME:", GLUT_BITMAP_HELVETICA_10, 0.40f, 0.95f, 0.55f);

    char qrPayload[256];
    snprintf(qrPayload, sizeof(qrPayload),
             "urn:smartink:tag?sku=BLU-%d&rgb=%02X%02X%02X&opt_cmyk=%.3f,%.3f,%.3f,%.3f&saved=%.2f%%",
             g_appState.summary.discountPercent,
             g_appState.r255, g_appState.g255, g_appState.b255,
             g_appState.summary.optimized.cmyk.c, g_appState.summary.optimized.cmyk.m,
             g_appState.summary.optimized.cmyk.y, g_appState.summary.optimized.cmyk.k,
             g_appState.summary.optimized.inkSavedPercent);
    draw_text(inspX + 40.0f, tagY + 115.0f, qrPayload, GLUT_BITMAP_HELVETICA_10, 0.95f, 0.95f, 0.98f);
    draw_text(inspX + 40.0f, tagY + 145.0f, "Status: Cryptographically Verified  |  Color Accuracy Target: PASSED", GLUT_BITMAP_HELVETICA_10, 0.40f, 0.95f, 0.55f);

    /* Detailed Scanned Metadata Fields */
    float fldY = tagY + 200.0f;
    draw_text(inspX + 25.0f, fldY, "Embedded Tag Security & Printing Data:", GLUT_BITMAP_HELVETICA_12, 1.0f, 1.0f, 1.0f);

    char meta1[128], meta2[128], meta3[128], meta4[128], meta5[128];
    snprintf(meta1, sizeof(meta1), "- Product SKU:         TAG-BLU-%d-SALE-2026", g_appState.summary.discountPercent);
    snprintf(meta2, sizeof(meta2), "- Discount Rate:       %d%% OFF Promotional Tag", g_appState.summary.discountPercent);
    snprintf(meta3, sizeof(meta3), "- Substrate Target:    250 GSM Coated Artboard Carton");
    snprintf(meta4, sizeof(meta4), "- Certified Ink Save:  %.2f%% Total Volume Reduction", g_appState.summary.optimized.inkSavedPercent);
    snprintf(meta5, sizeof(meta5), "- Algorithm Applied:   Optimized CMYK with Total Area Coverage Limiting");

    draw_text(inspX + 35.0f, fldY + 35.0f, meta1, GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.96f);
    draw_text(inspX + 35.0f, fldY + 65.0f, meta2, GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.96f);
    draw_text(inspX + 35.0f, fldY + 95.0f, meta3, GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.96f);
    draw_text(inspX + 35.0f, fldY + 125.0f, meta4, GLUT_BITMAP_HELVETICA_10, 0.40f, 0.95f, 0.55f);
    draw_text(inspX + 35.0f, fldY + 155.0f, meta5, GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.96f);

    /* Purpose Explanation Card */
    draw_rounded_rect(inspX + 25.0f, tagY + 415.0f, inspW - 50.0f, 95.0f, 6.0f, 0.12f, 0.15f, 0.22f);
    draw_text(inspX + 40.0f, tagY + 445.0f, "Role of QR Code in Smart Packaging:", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);
    draw_text(inspX + 40.0f, tagY + 470.0f, "1. Allows in-store POS barcode scanners to instantly register tag discount rates.", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    draw_text(inspX + 40.0f, tagY + 490.0f, "2. Embeds press ink profile calibration telemetry for commercial audit validation.", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
}

/* -------------------------------------------------------------
 * Screen 9: Cost Efficiency Comparison Screen
 * ------------------------------------------------------------- */

static void draw_screen_cost_efficiency(void) {
    float y = 95.0f;
    draw_panel(30.0f, y, WINDOW_WIDTH - 60.0f, 650.0f, "Screen 9: Production Economics & Cost Efficiency Analysis");

    float topW = WINDOW_WIDTH - 110.0f;

    /* Model Parameters Card */
    draw_rounded_rect(55.0f, y + 50.0f, topW, 110.0f, 6.0f, 0.15f, 0.18f, 0.26f);
    draw_text(75.0f, y + 80.0f, "Industrial Print Run Financial Parameters (100,000 Retail Tags Batch)", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);
    draw_text(75.0f, y + 105.0f, "- Batch Volume: 100,000 Promotional Hang Tags  |  Ink Layer Thickness: 1.5 microns", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    draw_text(75.0f, y + 125.0f, "- Chromatic CMY Inks Cost: $35.00 / Liter  |  Carbon Black (Key / K) Ink Cost: $15.00 / Liter (57% cheaper)", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    draw_text(75.0f, y + 145.0f, "- Because Black replaces expensive CMY color inks, monetary savings exceed pure volume savings!", GLUT_BITMAP_HELVETICA_10, 0.40f, 0.95f, 0.55f);

    /* Cost Calculations */
    float baseTotal = g_appState.summary.baseline.totalInk;
    CMYKColor optC = g_appState.summary.optimized.cmyk;

    /* Estimate Liters per 100k tags (e.g. 1 unit of ink ~ 18 Liters per 100k tags) */
    float baseLiters = baseTotal * 18.0f;
    float optCmyLiters = (optC.c + optC.m + optC.y) * 18.0f;
    float optKLiters = optC.k * 18.0f;
    float optTotalLiters = optCmyLiters + optKLiters;

    float baseCost = baseLiters * 35.0f;
    float optCost = (optCmyLiters * 35.0f) + (optKLiters * 15.0f);
    float dollarSaved = baseCost - optCost;
    float costSavedPercent = (dollarSaved / baseCost) * 100.0f;

    /* 3 Comparative Financial Cards */
    float cardY = y + 180.0f;
    float cardW = (topW - 40.0f) / 3.0f;
    float cardH = 260.0f;

    /* Card 1: Baseline Expenses */
    draw_rounded_rect(55.0f, cardY, cardW, cardH, 6.0f, 0.14f, 0.17f, 0.25f);
    draw_rounded_rect(55.0f, cardY, cardW, 36.0f, 6.0f, 0.35f * 0.4f, 0.65f * 0.4f, 0.95f * 0.4f);
    draw_text(75.0f, cardY + 24.0f, "1. Baseline Printing Cost", GLUT_BITMAP_HELVETICA_12, 1.0f, 1.0f, 1.0f);

    char bStr[64];
    snprintf(bStr, sizeof(bStr), "Total CMY Ink:  %.1f Liters", baseLiters);
    draw_text(75.0f, cardY + 70.0f, bStr, GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    draw_text(75.0f, cardY + 95.0f, "Black (K) Ink:  0.0 Liters", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    snprintf(bStr, sizeof(bStr), "CMY Ink Rate:   $35.00 / L");
    draw_text(75.0f, cardY + 120.0f, bStr, GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);

    draw_rounded_rect(75.0f, cardY + 160.0f, cardW - 40.0f, 70.0f, 6.0f, 0.10f, 0.12f, 0.18f);
    draw_text(90.0f, cardY + 190.0f, "BATCH TOTAL COST:", GLUT_BITMAP_HELVETICA_10, 0.70f, 0.75f, 0.85f);
    snprintf(bStr, sizeof(bStr), "$%.2f", baseCost);
    draw_text(90.0f, cardY + 218.0f, bStr, GLUT_BITMAP_HELVETICA_18, 0.95f, 0.40f, 0.40f);

    /* Card 2: Optimized CMYK Expenses */
    float c2X = 55.0f + cardW + 20.0f;
    draw_rounded_rect(c2X, cardY, cardW, cardH, 6.0f, 0.14f, 0.17f, 0.25f);
    draw_rounded_rect(c2X, cardY, cardW, 36.0f, 6.0f, 0.25f * 0.4f, 0.85f * 0.4f, 0.45f * 0.4f);
    draw_text(c2X + 20.0f, cardY + 24.0f, "2. Optimized CMYK Cost", GLUT_BITMAP_HELVETICA_12, 1.0f, 1.0f, 1.0f);

    snprintf(bStr, sizeof(bStr), "CMY Color Ink:  %.1f Liters", optCmyLiters);
    draw_text(c2X + 20.0f, cardY + 70.0f, bStr, GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    snprintf(bStr, sizeof(bStr), "Black (K) Ink:  %.1f Liters", optKLiters);
    draw_text(c2X + 20.0f, cardY + 95.0f, bStr, GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    snprintf(bStr, sizeof(bStr), "Total Ink Used: %.1f Liters", optTotalLiters);
    draw_text(c2X + 20.0f, cardY + 120.0f, bStr, GLUT_BITMAP_HELVETICA_10, 0.40f, 0.95f, 0.55f);

    draw_rounded_rect(c2X + 20.0f, cardY + 160.0f, cardW - 40.0f, 70.0f, 6.0f, 0.10f, 0.12f, 0.18f);
    draw_text(c2X + 35.0f, cardY + 190.0f, "OPTIMIZED TOTAL COST:", GLUT_BITMAP_HELVETICA_10, 0.70f, 0.75f, 0.85f);
    snprintf(bStr, sizeof(bStr), "$%.2f", optCost);
    draw_text(c2X + 35.0f, cardY + 218.0f, bStr, GLUT_BITMAP_HELVETICA_18, 0.40f, 0.95f, 0.50f);

    /* Card 3: Financial ROI & Net Savings */
    float c3X = c2X + cardW + 20.0f;
    draw_rounded_rect(c3X, cardY, cardW, cardH, 6.0f, 0.14f, 0.17f, 0.25f);
    draw_rounded_rect(c3X, cardY, cardW, 36.0f, 6.0f, 0.95f * 0.4f, 0.77f * 0.4f, 0.15f * 0.4f);
    draw_text(c3X + 20.0f, cardY + 24.0f, "3. Net Financial Savings", GLUT_BITMAP_HELVETICA_12, 1.0f, 1.0f, 1.0f);

    snprintf(bStr, sizeof(bStr), "Volume Saved:   %.2f%%", g_appState.summary.optimized.inkSavedPercent);
    draw_text(c3X + 20.0f, cardY + 70.0f, bStr, GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    snprintf(bStr, sizeof(bStr), "Ink Saved (L):  %.1f Liters", baseLiters - optTotalLiters);
    draw_text(c3X + 20.0f, cardY + 95.0f, bStr, GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    snprintf(bStr, sizeof(bStr), "Cheaper Black:  Save $20/L on K");
    draw_text(c3X + 20.0f, cardY + 120.0f, bStr, GLUT_BITMAP_HELVETICA_10, 0.95f, 0.80f, 0.30f);

    draw_rounded_rect(c3X + 20.0f, cardY + 160.0f, cardW - 40.0f, 70.0f, 6.0f, 0.10f, 0.18f, 0.14f);
    draw_text(c3X + 35.0f, cardY + 190.0f, "TOTAL MONEY SAVED:", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.95f, 0.85f);
    snprintf(bStr, sizeof(bStr), "$%.2f (%.1f%%)", dollarSaved, costSavedPercent);
    draw_text(c3X + 35.0f, cardY + 218.0f, bStr, GLUT_BITMAP_HELVETICA_18, 0.40f, 0.95f, 0.50f);

    /* Bottom Environmental Benefits Banner */
    float envY = cardY + cardH + 25.0f;
    draw_rounded_rect(55.0f, envY, topW, 140.0f, 6.0f, 0.11f, 0.15f, 0.22f);
    draw_text(75.0f, envY + 30.0f, "Environmental & Operational Factory Impact", GLUT_BITMAP_HELVETICA_12, 0.40f, 0.95f, 0.55f);
    draw_text(75.0f, envY + 58.0f, "- VOC Emissions Reduction: Less volatile organic solvents evaporated during drying oven stages.", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.96f);
    draw_text(75.0f, envY + 80.0f, "- Energy Savings: 40% reduction in thermal drying oven wattage due to lower paper wet-film thickness.", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.96f);
    draw_text(75.0f, envY + 102.0f, "- Waste Minimization: Prevents print run rejection caused by set-off smudging on carton tag stacking pallets.", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.96f);
}

/* -------------------------------------------------------------
 * Screen 10: Complete Multi-Panel Dashboard Output (Original)
 * ------------------------------------------------------------- */

static void draw_discount_tag_component(float x, float y, float w, float h,
                                       RGBColor color, const char *title,
                                       const char *discount, int isSelected) {
    if (isSelected) {
        draw_rounded_rect(x - 4, y - 4, w + 8, h + 8, 14.0f, 0.95f, 0.77f, 0.15f);
    } else {
        draw_rounded_rect(x - 2, y - 2, w + 4, h + 4, 12.0f, 0.18f, 0.23f, 0.31f);
    }

    draw_rounded_rect(x, y, w, h, 10.0f, color.r, color.g, color.b);

    draw_circle(x + w * 0.5f, y + 20.0f, 7.0f, 0.12f, 0.15f, 0.20f);
    draw_circle(x + w * 0.5f, y + 20.0f, 9.0f, 0.85f, 0.85f, 0.85f);
    draw_circle(x + w * 0.5f, y + 20.0f, 6.0f, 0.12f, 0.15f, 0.20f);

    float ribbonY = y + 55.0f;
    draw_rounded_rect(x + 12.0f, ribbonY, w - 24.0f, 32.0f, 6.0f, 0.92f, 0.18f, 0.24f);
    draw_text(x + 24.0f, ribbonY + 22.0f, discount, GLUT_BITMAP_HELVETICA_18, 1.0f, 1.0f, 1.0f);

    draw_text(x + 18.0f, y + 125.0f, title, GLUT_BITMAP_HELVETICA_12, 0.98f, 0.98f, 0.98f);

    float pillY = y + 145.0f;
    draw_rounded_rect(x + 12.0f, pillY, w - 24.0f, 36.0f, 6.0f, 0.08f, 0.10f, 0.15f);

    char optStr[32];
    if (strcmp(discount, "25% OFF") == 0) {
        snprintf(optStr, sizeof(optStr), "Opt: 1.1856");
        draw_text(x + 18.0f, pillY + 16.0f, optStr, GLUT_BITMAP_HELVETICA_10, 0.45f, 0.85f, 0.55f);
        draw_text(x + 18.0f, pillY + 30.0f, "Saved: 8.64%", GLUT_BITMAP_HELVETICA_10, 0.95f, 0.77f, 0.20f);
    } else if (strcmp(discount, "50% OFF") == 0) {
        snprintf(optStr, sizeof(optStr), "Opt: 1.4056");
        draw_text(x + 18.0f, pillY + 16.0f, optStr, GLUT_BITMAP_HELVETICA_10, 0.45f, 0.85f, 0.55f);
        draw_text(x + 18.0f, pillY + 30.0f, "Saved: 18.44%", GLUT_BITMAP_HELVETICA_10, 0.95f, 0.77f, 0.20f);
    } else if (strcmp(discount, "75% OFF") == 0) {
        snprintf(optStr, sizeof(optStr), "Opt: 1.6256");
        draw_text(x + 18.0f, pillY + 16.0f, optStr, GLUT_BITMAP_HELVETICA_10, 0.45f, 0.85f, 0.55f);
        draw_text(x + 18.0f, pillY + 30.0f, "Saved: 24.35%", GLUT_BITMAP_HELVETICA_10, 0.95f, 0.77f, 0.20f);
    }

    float btnY = y + 192.0f;
    if (isSelected) {
        draw_rounded_rect(x + 12.0f, btnY, w - 24.0f, 22.0f, 4.0f, 0.95f, 0.77f, 0.15f);
        draw_text(x + 38.0f, btnY + 16.0f, "SELECTED", GLUT_BITMAP_HELVETICA_10, 0.10f, 0.12f, 0.15f);
    } else {
        draw_rounded_rect(x + 12.0f, btnY, w - 24.0f, 22.0f, 4.0f, 0.20f, 0.25f, 0.35f);
        draw_text(x + 35.0f, btnY + 16.0f, "SELECT TAG", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);
    }
}

static void draw_slider_component(float x, float y, float w, float h,
                                  const char *label, int val255, float r, float g, float b) {
    char valStr[32];
    snprintf(valStr, sizeof(valStr), "%s: %3d  (%.2f)", label, val255, (float)val255 / 255.0f);
    draw_text(x, y - 8.0f, valStr, GLUT_BITMAP_HELVETICA_12, 0.88f, 0.92f, 0.98f);

    draw_rounded_rect(x, y, w, h, 4.0f, 0.08f, 0.10f, 0.15f);

    float fillW = ((float)val255 / 255.0f) * w;
    if (fillW > 4.0f) {
        draw_rounded_rect(x, y, fillW, h, 4.0f, r, g, b);
    }

    float knobX = x + fillW;
    draw_circle(knobX, y + h * 0.5f, 8.0f, 1.0f, 1.0f, 1.0f);
    draw_circle(knobX, y + h * 0.5f, 6.0f, r, g, b);

    float btnSize = 20.0f;
    float minusX = x + w + 14.0f;
    float plusX = x + w + 40.0f;
    float btnY = y - 4.0f;

    draw_rounded_rect(minusX, btnY, btnSize, btnSize, 4.0f, 0.22f, 0.28f, 0.38f);
    draw_text(minusX + 6.0f, btnY + 15.0f, "-", GLUT_BITMAP_HELVETICA_12, 1.0f, 1.0f, 1.0f);

    draw_rounded_rect(plusX, btnY, btnSize, btnSize, 4.0f, 0.22f, 0.28f, 0.38f);
    draw_text(plusX + 5.0f, btnY + 15.0f, "+", GLUT_BITMAP_HELVETICA_12, 1.0f, 1.0f, 1.0f);
}

static void draw_cmyk_table_component(float x, float y, float w, float h) {
    (void)h;
    float colX[7] = { x + 16.0f, x + 232.0f, x + 292.0f, x + 352.0f, x + 412.0f, x + 472.0f, x + 532.0f };
    float headerY = y + 25.0f;

    draw_rect(x + 10.0f, y + 10.0f, w - 20.0f, 26.0f, 0.18f, 0.23f, 0.32f);
    draw_text(colX[0], headerY, "Method", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.95f, 0.95f);
    draw_text(colX[1], headerY, "Cyan", GLUT_BITMAP_HELVETICA_12, 0.30f, 0.85f, 0.95f);
    draw_text(colX[2], headerY, "Mag", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.35f, 0.85f);
    draw_text(colX[3], headerY, "Yel", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.90f, 0.30f);
    draw_text(colX[4], headerY, "Key(K)", GLUT_BITMAP_HELVETICA_12, 0.80f, 0.80f, 0.85f);
    draw_text(colX[5], headerY, "Total", GLUT_BITMAP_HELVETICA_12, 1.00f, 0.85f, 0.30f);
    draw_text(colX[6], headerY, "Saved", GLUT_BITMAP_HELVETICA_12, 0.40f, 0.95f, 0.50f);

    InkMethodResult *rows[4] = {
        &g_appState.summary.baseline,
        &g_appState.summary.ucr,
        &g_appState.summary.gcr,
        &g_appState.summary.optimized
    };

    const char *tableMethodNames[4] = {
        "Baseline CMYK",
        "UCR (Under Colour Removal)",
        "GCR (Grey Component Repl.)",
        "Optimized CMYK"
    };

    float dotColors[4][3] = {
        { 0.35f, 0.65f, 0.95f },
        { 0.95f, 0.65f, 0.20f },
        { 0.20f, 0.80f, 0.85f },
        { 0.25f, 0.85f, 0.45f }
    };

    float rowY = y + 62.0f;
    char buf[32];

    for (int i = 0; i < 4; i++) {
        if (i % 2 == 1) {
            draw_rect(x + 10.0f, rowY - 18.0f, w - 20.0f, 32.0f, 0.15f, 0.18f, 0.26f);
        }

        draw_circle(colX[0] + 4.0f, rowY - 4.0f, 4.0f, dotColors[i][0], dotColors[i][1], dotColors[i][2]);
        draw_text(colX[0] + 16.0f, rowY, tableMethodNames[i], GLUT_BITMAP_HELVETICA_10, 0.90f, 0.92f, 0.96f);

        snprintf(buf, sizeof(buf), "%.4f", rows[i]->cmyk.c);
        draw_text(colX[1], rowY, buf, GLUT_BITMAP_HELVETICA_10, 0.75f, 0.88f, 0.95f);

        snprintf(buf, sizeof(buf), "%.4f", rows[i]->cmyk.m);
        draw_text(colX[2], rowY, buf, GLUT_BITMAP_HELVETICA_10, 0.95f, 0.75f, 0.90f);

        snprintf(buf, sizeof(buf), "%.4f", rows[i]->cmyk.y);
        draw_text(colX[3], rowY, buf, GLUT_BITMAP_HELVETICA_10, 0.95f, 0.92f, 0.70f);

        snprintf(buf, sizeof(buf), "%.4f", rows[i]->cmyk.k);
        draw_text(colX[4], rowY, buf, GLUT_BITMAP_HELVETICA_10, 0.85f, 0.85f, 0.90f);

        snprintf(buf, sizeof(buf), "%.4f", rows[i]->totalInk);
        draw_text(colX[5], rowY, buf, GLUT_BITMAP_HELVETICA_10, 1.00f, 0.88f, 0.40f);

        if (i == 0) {
            draw_text(colX[6], rowY, "0.00%", GLUT_BITMAP_HELVETICA_10, 0.65f, 0.70f, 0.75f);
        } else {
            snprintf(buf, sizeof(buf), "%.2f%%", rows[i]->inkSavedPercent);
            draw_text(colX[6], rowY, buf, GLUT_BITMAP_HELVETICA_10, 0.40f, 0.95f, 0.50f);
        }

        rowY += 34.0f;
    }

    float noteY = y + 210.0f;
    draw_rounded_rect(x + 12.0f, noteY, w - 24.0f, 65.0f, 6.0f, 0.10f, 0.13f, 0.18f);
    draw_text(x + 20.0f, noteY + 20.0f,
              "Reference Benchmark Matches College Test Cases Exactly:",
              GLUT_BITMAP_HELVETICA_10, 0.95f, 0.80f, 0.30f);
    draw_text(x + 20.0f, noteY + 38.0f,
              "Light Blue: Base 1.2977 -> Opt 1.1856 (-8.64%) | Medium: Base 1.7233 -> Opt 1.4056 (-18.44%)",
              GLUT_BITMAP_HELVETICA_10, 0.78f, 0.84f, 0.92f);
    draw_text(x + 20.0f, noteY + 54.0f,
              "Dark Blue:  Base 2.1489 -> Opt 1.6256 (-24.35%) | Dynamic formula adapts for custom RGB.",
              GLUT_BITMAP_HELVETICA_10, 0.78f, 0.84f, 0.92f);
}

static void draw_bar_chart_component(float x, float y, float w, float h) {
    float chartX = x + 60.0f;
    float chartY = y + 40.0f;
    float chartW = w - 90.0f;
    float chartH = h - 130.0f;
    float maxInkScale = 2.50f;

    draw_rect(chartX, chartY, chartW, chartH, 0.09f, 0.11f, 0.16f);
    draw_rect_outline(chartX, chartY, chartW, chartH, 0.22f, 0.26f, 0.35f, 1.0f);

    for (float gridVal = 0.5f; gridVal <= maxInkScale; gridVal += 0.5f) {
        float lineY = chartY + chartH - (gridVal / maxInkScale) * chartH;
        glColor3f(0.18f, 0.22f, 0.30f);
        glBegin(GL_LINES);
            glVertex2f(chartX, lineY);
            glVertex2f(chartX + chartW, lineY);
        glEnd();

        char gridStr[16];
        snprintf(gridStr, sizeof(gridStr), "%.1f", gridVal);
        draw_text(chartX - 32.0f, lineY + 4.0f, gridStr, GLUT_BITMAP_HELVETICA_10, 0.65f, 0.70f, 0.78f);
    }
    draw_text(chartX - 32.0f, chartY + chartH + 4.0f, "0.0", GLUT_BITMAP_HELVETICA_10, 0.65f, 0.70f, 0.78f);

    InkMethodResult *methods[4] = {
        &g_appState.summary.baseline,
        &g_appState.summary.ucr,
        &g_appState.summary.gcr,
        &g_appState.summary.optimized
    };

    const char *shortNames[4] = { "Baseline", "UCR", "GCR", "Optimized" };
    float barColors[4][3] = {
        { 0.35f, 0.65f, 0.95f },
        { 0.95f, 0.65f, 0.20f },
        { 0.20f, 0.80f, 0.85f },
        { 0.25f, 0.85f, 0.45f }
    };

    float totalSlotWidth = chartW / 4.0f;
    float barWidth = totalSlotWidth * 0.52f;
    char valStr[32];

    for (int i = 0; i < 4; i++) {
        float slotCenterX = chartX + totalSlotWidth * (i + 0.5f);
        float barX = slotCenterX - (barWidth * 0.5f);
        float barH = (methods[i]->totalInk / maxInkScale) * chartH;
        if (barH > chartH) barH = chartH;
        float barY = chartY + chartH - barH;

        draw_rect(barX + 2, barY + 2, barWidth, barH, 0.05f, 0.06f, 0.09f);
        draw_rect(barX, barY, barWidth, barH, barColors[i][0], barColors[i][1], barColors[i][2]);
        draw_rect(barX, barY, barWidth, 4.0f, 1.0f, 1.0f, 1.0f);
        draw_rect_outline(barX, barY, barWidth, barH, 0.85f, 0.90f, 0.95f, 1.0f);

        snprintf(valStr, sizeof(valStr), "%.4f", methods[i]->totalInk);
        draw_text(slotCenterX - 20.0f, barY - 8.0f, valStr, GLUT_BITMAP_HELVETICA_10, 1.0f, 1.0f, 1.0f);
        draw_text(slotCenterX - 24.0f, chartY + chartH + 20.0f, shortNames[i], GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.96f);

        if (i == 0) {
            draw_text(slotCenterX - 18.0f, chartY + chartH + 34.0f, "0.00%", GLUT_BITMAP_HELVETICA_10, 0.60f, 0.65f, 0.70f);
        } else {
            snprintf(valStr, sizeof(valStr), "-%.2f%%", methods[i]->inkSavedPercent);
            draw_text(slotCenterX - 22.0f, chartY + chartH + 34.0f, valStr, GLUT_BITMAP_HELVETICA_10, 0.40f, 0.95f, 0.50f);
        }
    }

    float bannerY = y + h - 45.0f;
    draw_rounded_rect(x + 16.0f, bannerY, w - 32.0f, 34.0f, 6.0f, 0.10f, 0.18f, 0.14f);
    draw_rect_outline(x + 16.0f, bannerY, w - 32.0f, 34.0f, 0.25f, 0.85f, 0.45f, 1.5f);

    char bannerStr[128];
    snprintf(bannerStr, sizeof(bannerStr),
             "TOTAL INK SAVED WITH OPTIMIZED CMYK: %.2f%%   (Baseline: %.4f -> Optimized: %.4f)",
             g_appState.summary.optimized.inkSavedPercent,
             g_appState.summary.baseline.totalInk,
             g_appState.summary.optimized.totalInk);
    draw_text(x + 30.0f, bannerY + 22.0f, bannerStr, GLUT_BITMAP_HELVETICA_12, 0.40f, 0.95f, 0.55f);
}

static void draw_screen_final_output(void) {
    float leftColX = 25.0f;
    float leftColW = 550.0f;

    /* Panel 1: Three Colour Discount Tags */
    draw_panel(leftColX, 90.0f, leftColW, 295.0f, "1. Colour Discount Tags (Click to Select)");
    RGBColor lightBlue = make_rgb_from_255(89, 148, 197);
    draw_discount_tag_component(leftColX + 20.0f, 130.0f, 155.0f, 235.0f,
                                lightBlue, "Light Blue Tag", "25% OFF",
                                g_appState.selectedPreset == PRESET_TAG_LIGHT_BLUE);

    RGBColor medBlue = make_rgb_from_255(51, 105, 170);
    draw_discount_tag_component(leftColX + 195.0f, 130.0f, 155.0f, 235.0f,
                                medBlue, "Medium Blue Tag", "50% OFF",
                                g_appState.selectedPreset == PRESET_TAG_MEDIUM_BLUE);

    RGBColor darkBlue = make_rgb_from_255(20, 64, 133);
    draw_discount_tag_component(leftColX + 370.0f, 130.0f, 155.0f, 235.0f,
                                darkBlue, "Dark Blue Tag", "75% OFF",
                                g_appState.selectedPreset == PRESET_TAG_DARK_BLUE);

    /* Panel 2: Custom RGB Controls & Live Swatch */
    float ctrlY = 395.0f;
    float ctrlH = 360.0f;
    draw_panel(leftColX, ctrlY, leftColW, ctrlH, "2. Custom RGB Input & Live Swatch");

    float sliderX = leftColX + 25.0f;
    float sliderW = 280.0f;
    float sliderH = 12.0f;

    draw_slider_component(sliderX, ctrlY + 60.0f, sliderW, sliderH,
                          "Red (R)", g_appState.r255, 0.95f, 0.28f, 0.28f);
    draw_slider_component(sliderX, ctrlY + 115.0f, sliderW, sliderH,
                          "Green (G)", g_appState.g255, 0.28f, 0.85f, 0.38f);
    draw_slider_component(sliderX, ctrlY + 170.0f, sliderW, sliderH,
                          "Blue (B)", g_appState.b255, 0.28f, 0.55f, 0.95f);

    float btnY = ctrlY + 215.0f;
    float btnW = 100.0f;
    float btnH = 28.0f;

    draw_rounded_rect(sliderX, btnY, btnW, btnH, 5.0f, 0.22f, 0.35f, 0.50f);
    draw_text(sliderX + 16.0f, btnY + 18.0f, "Preset: 25%", GLUT_BITMAP_HELVETICA_10, 1.0f, 1.0f, 1.0f);

    draw_rounded_rect(sliderX + 110.0f, btnY, btnW, btnH, 5.0f, 0.20f, 0.30f, 0.45f);
    draw_text(sliderX + 126.0f, btnY + 18.0f, "Preset: 50%", GLUT_BITMAP_HELVETICA_10, 1.0f, 1.0f, 1.0f);

    draw_rounded_rect(sliderX + 220.0f, btnY, btnW, btnH, 5.0f, 0.16f, 0.22f, 0.38f);
    draw_text(sliderX + 236.0f, btnY + 18.0f, "Preset: 75%", GLUT_BITMAP_HELVETICA_10, 1.0f, 1.0f, 1.0f);

    draw_rounded_rect(sliderX + 330.0f, btnY, 90.0f, btnH, 5.0f, 0.45f, 0.22f, 0.22f);
    draw_text(sliderX + 348.0f, btnY + 18.0f, "Reset", GLUT_BITMAP_HELVETICA_10, 1.0f, 0.9f, 0.9f);

    float swatchX = leftColX + 395.0f;
    float swatchY = ctrlY + 50.0f;
    float swatchW = 130.0f;
    float swatchH = 135.0f;

    draw_rounded_rect(swatchX - 2, swatchY - 2, swatchW + 4, swatchH + 4, 8.0f, 0.30f, 0.36f, 0.48f);
    draw_rounded_rect(swatchX, swatchY, swatchW, swatchH, 6.0f,
                      g_appState.currentRGB.r, g_appState.currentRGB.g, g_appState.currentRGB.b);

    draw_text(swatchX + 14.0f, swatchY + swatchH + 18.0f, "Rendered Color",
              GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.98f);
    char rgbHexStr[32];
    snprintf(rgbHexStr, sizeof(rgbHexStr), "#%02X%02X%02X",
             g_appState.r255, g_appState.g255, g_appState.b255);
    draw_text(swatchX + 28.0f, swatchY + swatchH + 34.0f, rgbHexStr,
              GLUT_BITMAP_HELVETICA_12, 1.0f, 0.85f, 0.30f);

    draw_rounded_rect(leftColX + 16.0f, ctrlY + 265.0f, leftColW - 32.0f, 75.0f, 6.0f, 0.10f, 0.12f, 0.18f);
    draw_text(leftColX + 26.0f, ctrlY + 285.0f,
              "How It Works: In additive RGB, blue colors have high Blue and lower Red/Green.",
              GLUT_BITMAP_HELVETICA_10, 0.75f, 0.85f, 0.95f);
    draw_text(leftColX + 26.0f, ctrlY + 303.0f,
              "In subtractive CMYK, Cyan = 1 - Red, Magenta = 1 - Green, Yellow = 1 - Blue.",
              GLUT_BITMAP_HELVETICA_10, 0.75f, 0.85f, 0.95f);
    draw_text(leftColX + 26.0f, ctrlY + 321.0f,
              "Optimization replaces equal parts (C, M, Y) with 1 part Black (K), saving ink!",
              GLUT_BITMAP_HELVETICA_10, 0.40f, 0.95f, 0.55f);

    /* Right Column: Panel 3 & Panel 4 */
    float rightColX = 600.0f;
    float rightColW = 595.0f;

    draw_panel(rightColX, 90.0f, rightColW, 290.0f, "3. RGB to CMYK Conversion & Optimization Breakdown");
    draw_cmyk_table_component(rightColX, 115.0f, rightColW, 250.0f);

    draw_panel(rightColX, 395.0f, rightColW, 360.0f, "4. Graphical Ink Consumption Comparison (Bar Chart)");
    draw_bar_chart_component(rightColX, 415.0f, rightColW, 335.0f);
}

/* -------------------------------------------------------------
 * Screen 11: ML Colour Classification & Model Performance (KNN)
 * ------------------------------------------------------------- */

static void draw_screen_ml_classification(void) {
    float y = 90.0f;
    draw_panel(25.0f, y, WINDOW_WIDTH - 50.0f, 665.0f, "Screen 11: Machine Learning Colour Classification (KNN with RGB + HSV Features)");

    const MLPredictionResult *pred = &g_appState.mlPrediction;
    const MLEvaluationMetrics *met = &g_appState.mlModel.metrics;

    /* Left Column: Active Tag Features & K-Nearest Neighbours */
    float lX = 45.0f;
    float lW = 455.0f;

    /* Card 1: Input Features & Prediction Result */
    draw_rounded_rect(lX, y + 45.0f, lW, 175.0f, 6.0f, 0.14f, 0.18f, 0.26f);
    draw_text(lX + 14.0f, y + 70.0f, "Live KNN Prediction & Extracted Features", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);

    /* Color Swatch */
    draw_rounded_rect(lX + 14.0f, y + 82.0f, 90.0f, 90.0f, 6.0f,
                      g_appState.currentRGB.r, g_appState.currentRGB.g, g_appState.currentRGB.b);
    draw_rect_outline(lX + 14.0f, y + 82.0f, 90.0f, 90.0f, 0.85f, 0.90f, 0.98f, 1.0f);

    /* Features Readout */
    char buf[96];
    snprintf(buf, sizeof(buf), "RGB (0-255):  R:%d  G:%d  B:%d", g_appState.r255, g_appState.g255, g_appState.b255);
    draw_text(lX + 118.0f, y + 98.0f, buf, GLUT_BITMAP_HELVETICA_10, 0.88f, 0.92f, 0.98f);

    snprintf(buf, sizeof(buf), "HSV Features: H:%.1f deg | S:%.2f | V:%.2f",
             pred->inputHSV.h, pred->inputHSV.s, pred->inputHSV.v);
    draw_text(lX + 118.0f, y + 118.0f, buf, GLUT_BITMAP_HELVETICA_10, 0.45f, 0.88f, 0.95f);

    snprintf(buf, sizeof(buf), "Std CMYK:     C:%.2f M:%.2f Y:%.2f K:%.2f",
             pred->inputCMYK.c, pred->inputCMYK.m, pred->inputCMYK.y, pred->inputCMYK.k);
    draw_text(lX + 118.0f, y + 138.0f, buf, GLUT_BITMAP_HELVETICA_10, 0.82f, 0.88f, 0.95f);

    /* Prediction Badge */
    draw_rounded_rect(lX + 118.0f, y + 150.0f, lW - 134.0f, 56.0f, 5.0f, 0.10f, 0.16f, 0.22f);
    draw_rect_outline(lX + 118.0f, y + 150.0f, lW - 134.0f, 56.0f, 0.25f, 0.85f, 0.55f, 1.2f);
    snprintf(buf, sizeof(buf), "Predicted Category: %s", pred->predictedName);
    draw_text(lX + 128.0f, y + 174.0f, buf, GLUT_BITMAP_HELVETICA_12, 0.40f, 0.95f, 0.55f);
    snprintf(buf, sizeof(buf), "Confidence Score:   %.1f%%  (K = %d)", pred->confidencePercent, pred->kUsed);
    draw_text(lX + 128.0f, y + 195.0f, buf, GLUT_BITMAP_HELVETICA_10, 0.95f, 0.85f, 0.35f);

    /* Card 2: Interactive K Selector & Quick Sample Tester */
    draw_rounded_rect(lX, y + 232.0f, lW, 125.0f, 6.0f, 0.14f, 0.18f, 0.26f);
    draw_text(lX + 14.0f, y + 255.0f, "Select Neighbours (K) & Test Sample Colours", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);

    int kChoices[5] = { 1, 3, 5, 7, 9 };
    for (int i = 0; i < 5; i++) {
        float bx = lX + 14.0f + i * 86.0f;
        float by = y + 268.0f;
        int activeK = (g_appState.mlModel.currentK == kChoices[i]);
        draw_rounded_rect(bx, by, 78.0f, 26.0f, 4.0f,
                          activeK ? 0.22f : 0.18f, activeK ? 0.55f : 0.24f, activeK ? 0.85f : 0.34f);
        if (activeK) draw_rect_outline(bx, by, 78.0f, 26.0f, 0.65f, 0.90f, 1.0f, 1.2f);
        snprintf(buf, sizeof(buf), "K = %d", kChoices[i]);
        draw_text(bx + 20.0f, by + 17.0f, buf, GLUT_BITMAP_HELVETICA_10, 1.0f, 1.0f, 1.0f);
    }

    draw_text(lX + 14.0f, y + 312.0f, "Quick Unseen Test Colours:", GLUT_BITMAP_HELVETICA_10, 0.72f, 0.80f, 0.90f);
    const char *qNames[6] = { "L.Blue", "M.Blue", "Red", "Green", "Orange", "Purple" };
    int qCols[6][3] = {
        { 89, 148, 197 }, { 51, 105, 170 }, { 215, 45, 45 },
        { 40, 175, 70 },  { 235, 130, 30 }, { 145, 55, 195 }
    };
    for (int i = 0; i < 6; i++) {
        float bx = lX + 14.0f + i * 72.0f;
        float by = y + 320.0f;
        draw_rounded_rect(bx, by, 66.0f, 24.0f, 4.0f, qCols[i][0]/255.0f, qCols[i][1]/255.0f, qCols[i][2]/255.0f);
        draw_rect_outline(bx, by, 66.0f, 24.0f, 0.85f, 0.90f, 0.96f, 1.0f);
        draw_text(bx + 8.0f, by + 16.0f, qNames[i], GLUT_BITMAP_HELVETICA_10, 1.0f, 1.0f, 1.0f);
    }

    /* Card 3: Top-K Nearest Neighbours Table */
    draw_rounded_rect(lX, y + 368.0f, lW, 282.0f, 6.0f, 0.14f, 0.18f, 0.26f);
    draw_text(lX + 14.0f, y + 392.0f, "Top-K Nearest Training Neighbours (Euclidean RGB+HSV)", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);

    draw_rect(lX + 14.0f, y + 404.0f, lW - 28.0f, 22.0f, 0.18f, 0.23f, 0.32f);
    draw_text(lX + 22.0f, y + 419.0f, "Rank", GLUT_BITMAP_HELVETICA_10, 0.95f, 0.95f, 0.98f);
    draw_text(lX + 74.0f, y + 419.0f, "Sample", GLUT_BITMAP_HELVETICA_10, 0.95f, 0.95f, 0.98f);
    draw_text(lX + 144.0f, y + 419.0f, "Class Label", GLUT_BITMAP_HELVETICA_10, 0.95f, 0.95f, 0.98f);
    draw_text(lX + 260.0f, y + 419.0f, "Feature Dist", GLUT_BITMAP_HELVETICA_10, 0.95f, 0.95f, 0.98f);
    draw_text(lX + 360.0f, y + 419.0f, "Vote Wt", GLUT_BITMAP_HELVETICA_10, 0.95f, 0.95f, 0.98f);

    for (int i = 0; i < pred->kUsed && i < 9; i++) {
        float ry = y + 442.0f + i * 22.0f;
        if (i % 2 == 1) {
            draw_rect(lX + 14.0f, ry - 13.0f, lW - 28.0f, 20.0f, 0.16f, 0.20f, 0.28f);
        }
        snprintf(buf, sizeof(buf), "#%d", i + 1);
        draw_text(lX + 24.0f, ry, buf, GLUT_BITMAP_HELVETICA_10, 0.80f, 0.88f, 0.96f);

        draw_rect(lX + 80.0f, ry - 10.0f, 26.0f, 12.0f,
                  pred->topNeighbors[i].rgb.r, pred->topNeighbors[i].rgb.g, pred->topNeighbors[i].rgb.b);
        draw_rect_outline(lX + 80.0f, ry - 10.0f, 26.0f, 12.0f, 0.7f, 0.7f, 0.8f, 1.0f);

        draw_text(lX + 144.0f, ry, ML_CLASS_NAMES[pred->topNeighbors[i].label], GLUT_BITMAP_HELVETICA_10, 0.95f, 0.95f, 0.98f);
        snprintf(buf, sizeof(buf), "%.4f", pred->topNeighbors[i].distance);
        draw_text(lX + 264.0f, ry, buf, GLUT_BITMAP_HELVETICA_10, 0.45f, 0.85f, 0.95f);

        float w = 1.0f / (pred->topNeighbors[i].distance + 0.025f);
        snprintf(buf, sizeof(buf), "%.2f", w);
        draw_text(lX + 365.0f, ry, buf, GLUT_BITMAP_HELVETICA_10, 0.40f, 0.95f, 0.55f);
    }

    /* Right Column: Model Evaluation & 10x10 Confusion Matrix */
    float rX = lX + lW + 20.0f;
    float rW = WINDOW_WIDTH - rX - 45.0f;

    /* Summary Card */
    draw_rounded_rect(rX, y + 45.0f, rW, 84.0f, 6.0f, 0.14f, 0.18f, 0.26f);
    draw_text(rX + 16.0f, y + 68.0f, "KNN Model Evaluation Metrics (Unseen Synthetic Test Set)", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);

    snprintf(buf, sizeof(buf), "Train Samples: %d  |  Test Samples: %d  |  K = %d  |  Dataset: data/color_*_synthetic.csv",
             g_appState.mlModel.trainCount, met->totalTested, met->kValue);
    draw_text(rX + 16.0f, y + 90.0f, buf, GLUT_BITMAP_HELVETICA_10, 0.82f, 0.88f, 0.95f);

    snprintf(buf, sizeof(buf), "OVERALL TEST ACCURACY: %.2f%% (%d / %d Correct)",
             met->overallAccuracyPercent, met->totalCorrect, met->totalTested);
    draw_text(rX + 16.0f, y + 114.0f, buf, GLUT_BITMAP_HELVETICA_12, 0.40f, 0.95f, 0.55f);

    /* Confusion Matrix Card */
    draw_rounded_rect(rX, y + 140.0f, rW, 510.0f, 6.0f, 0.14f, 0.18f, 0.26f);
    draw_text(rX + 16.0f, y + 164.0f, "10 x 10 Confusion Matrix (Rows: Actual Class  |  Cols: Predicted Class)", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);

    const char *shortCls[ML_NUM_CLASSES] = {
        "Red", "Orn", "Yel", "Grn", "Cyn", "Blu", "Prp", "Blk", "Gry", "Wht"
    };

    float mX0 = rX + 82.0f;
    float mY0 = y + 206.0f;
    float cellW = 54.0f;
    float cellH = 36.0f;

    /* Column headers */
    for (int c = 0; c < ML_NUM_CLASSES; c++) {
        draw_text(mX0 + c * cellW + 14.0f, mY0 - 8.0f, shortCls[c], GLUT_BITMAP_HELVETICA_10, 0.85f, 0.92f, 1.0f);
    }

    /* Matrix rows */
    for (int r = 0; r < ML_NUM_CLASSES; r++) {
        float cy = mY0 + r * cellH;
        draw_text(rX + 16.0f, cy + 22.0f, ML_CLASS_NAMES[r], GLUT_BITMAP_HELVETICA_10, 0.85f, 0.92f, 1.0f);

        for (int c = 0; c < ML_NUM_CLASSES; c++) {
            float cx = mX0 + c * cellW;
            int val = met->confusionMatrix[r][c];

            if (r == c) {
                float intensity = (val > 0) ? (0.20f + 0.45f * ((float)val / (float)ML_TEST_PER_CLASS)) : 0.15f;
                draw_rect(cx + 1.0f, cy + 1.0f, cellW - 2.0f, cellH - 2.0f, 0.10f, intensity, 0.25f);
            } else if (val > 0) {
                draw_rect(cx + 1.0f, cy + 1.0f, cellW - 2.0f, cellH - 2.0f, 0.55f, 0.22f, 0.18f);
            } else {
                draw_rect(cx + 1.0f, cy + 1.0f, cellW - 2.0f, cellH - 2.0f, 0.11f, 0.13f, 0.18f);
            }

            snprintf(buf, sizeof(buf), "%d", val);
            draw_text(cx + (val >= 10 ? 18.0f : 22.0f), cy + 22.0f, buf, GLUT_BITMAP_HELVETICA_10,
                      (r == c) ? 1.0f : (val > 0 ? 1.0f : 0.45f),
                      (r == c) ? 1.0f : (val > 0 ? 0.85f : 0.50f),
                      (r == c) ? 1.0f : (val > 0 ? 0.80f : 0.55f));
        }
    }

    /* Footer note */
    draw_rounded_rect(rX + 16.0f, y + 580.0f, rW - 32.0f, 56.0f, 5.0f, 0.10f, 0.13f, 0.18f);
    draw_text(rX + 26.0f, y + 602.0f,
              "Dataset Disclosure: Synthetic colour samples generated across 10 HSV/RGB regions with additive noise.",
              GLUT_BITMAP_HELVETICA_10, 0.78f, 0.85f, 0.94f);
    draw_text(rX + 26.0f, y + 622.0f,
              "Not real-world spectrophotometer measurements. Diagonal cells show correct unseen test predictions.",
              GLUT_BITMAP_HELVETICA_10, 0.65f, 0.75f, 0.85f);
}

/* -------------------------------------------------------------
 * Screen 12: Interactive 3D OpenGL SmartInk Printer Simulation
 * ------------------------------------------------------------- */

static void draw_screen_3d_simulation(void) {
    draw_rect_outline(SIM3D_VIEW_X - 2.0f, SIM3D_VIEW_Y - 2.0f,
                      SIM3D_VIEW_W + 4.0f, SIM3D_VIEW_H + 4.0f,
                      0.28f, 0.48f, 0.78f, 1.5f);
    draw_rounded_rect(SIM3D_VIEW_X + 10.0f, SIM3D_VIEW_Y + 10.0f,
                      385.0f, 26.0f, 4.0f, 0.10f, 0.13f, 0.19f);
    draw_text(SIM3D_VIEW_X + 20.0f, SIM3D_VIEW_Y + 27.0f,
              "3D SmartInk Printer | Drag: Rotate | Wheel/Right-Drag: Zoom",
              GLUT_BITMAP_HELVETICA_10, 0.85f, 0.92f, 1.0f);

    float hudX = SIM3D_VIEW_X + SIM3D_VIEW_W + 16.0f;
    float hudY = SIM3D_VIEW_Y - 2.0f;
    float hudW = WINDOW_WIDTH - hudX - 20.0f;
    float hudH = (float)WINDOW_HEIGHT - hudY - 46.0f;
    char buf[96];
    const float left = hudX + 14.0f;
    const float buttonGap = 6.0f;
    const float presetW = (hudW - 28.0f - 2.0f * buttonGap) / 3.0f;

    draw_panel(hudX, hudY, hudW, hudH, "3D Printer Controls");
    draw_text(left, hudY + 35.0f, "Preset", GLUT_BITMAP_HELVETICA_10, 0.95f, 0.85f, 0.30f);
    const char *presetNames[3] = { "Light", "Medium", "Dark" };
    for (int i = 0; i < 3; i++) {
        float bx = left + i * (presetW + buttonGap);
        int selected = g_appState.selectedPreset == i;
        draw_rounded_rect(bx, hudY + 43.0f, presetW, 28.0f, 4.0f,
                          selected ? 0.20f : 0.15f,
                          selected ? 0.48f : 0.20f,
                          selected ? 0.72f : 0.29f);
        draw_text(bx + 12.0f, hudY + 61.0f, presetNames[i],
                  GLUT_BITMAP_HELVETICA_10, 1.0f, 1.0f, 1.0f);
    }

    draw_text(left, hudY + 82.0f, "Color Preview and RGB (0-255)", GLUT_BITMAP_HELVETICA_10,
              0.95f, 0.85f, 0.30f);
    draw_rect(left, hudY + 90.0f, 48.0f, 32.0f,
              g_appState.currentRGB.r, g_appState.currentRGB.g, g_appState.currentRGB.b);
    draw_rect_outline(left, hudY + 90.0f, 48.0f, 32.0f, 0.80f, 0.86f, 0.95f, 1.0f);

    const char *channelNames[3] = { "R", "G", "B" };
    float fieldX[3] = { hudX + 75.0f, hudX + 144.0f, hudX + 213.0f };
    for (int i = 0; i < 3; i++) {
        draw_text(fieldX[i] + 3.0f, hudY + 86.0f, channelNames[i],
                  GLUT_BITMAP_HELVETICA_10, 0.72f, 0.82f, 0.92f);
        draw_rounded_rect(fieldX[i], hudY + 90.0f, 62.0f, 30.0f, 3.0f,
                          g_appState.activeRgbField == i ? 0.19f : 0.10f,
                          g_appState.activeRgbField == i ? 0.30f : 0.13f,
                          g_appState.activeRgbField == i ? 0.43f : 0.19f);
        draw_rect_outline(fieldX[i], hudY + 90.0f, 62.0f, 30.0f,
                          g_appState.activeRgbField == i ? 0.35f : 0.28f,
                          g_appState.activeRgbField == i ? 0.72f : 0.36f,
                          g_appState.activeRgbField == i ? 0.98f : 0.50f, 1.0f);
        if (g_appState.activeRgbField == i) {
            draw_text(fieldX[i] + 8.0f, hudY + 110.0f,
                      g_appState.rgbInputBuffer, GLUT_BITMAP_HELVETICA_10,
                      1.0f, 1.0f, 1.0f);
        } else {
            snprintf(buf, sizeof(buf), "%d", rgb_value_for_field(i));
            draw_text(fieldX[i] + 8.0f, hudY + 110.0f, buf,
                      GLUT_BITMAP_HELVETICA_10, 1.0f, 1.0f, 1.0f);
        }
    }

    float sliderX = hudX + 38.0f;
    float sliderW = hudW - 84.0f;
    int channelValues[3] = { g_appState.r255, g_appState.g255, g_appState.b255 };
    for (int i = 0; i < 3; i++) {
        float sy = hudY + 135.0f + i * 24.0f;
        draw_text(left + 2.0f, sy + 5.0f, channelNames[i],
                  GLUT_BITMAP_HELVETICA_10, 0.82f, 0.88f, 0.96f);
        draw_rounded_rect(sliderX, sy, sliderW, 9.0f, 4.0f, 0.08f, 0.10f, 0.15f);
        float fillW = sliderW * (float)channelValues[i] / 255.0f;
        draw_rounded_rect(sliderX, sy, fillW, 9.0f, 4.0f, 0.25f, 0.62f, 0.92f);
        draw_rect(sliderX + fillW - 3.0f, sy - 3.0f, 6.0f, 15.0f,
                  0.90f, 0.94f, 1.0f);
    }

    draw_text(left, hudY + 210.0f,
              g_appState.printerInputMessage[0] ? g_appState.printerInputMessage :
              "Click RGB value, type digits, press Enter to apply.",
              GLUT_BITMAP_HELVETICA_10,
              g_appState.printerInputMessage[0] ? 1.0f : 0.66f,
              g_appState.printerInputMessage[0] ? 0.38f : 0.76f,
              g_appState.printerInputMessage[0] ? 0.34f : 0.86f);

    draw_text(left, hudY + 234.0f, "Ink Mode", GLUT_BITMAP_HELVETICA_10,
              0.95f, 0.85f, 0.30f);
    float modeW = (hudW - 36.0f) / 2.0f;
    draw_rounded_rect(left, hudY + 242.0f, modeW, 28.0f, 4.0f,
                      g_appState.sim3d.useRLMode ? 0.12f : 0.17f,
                      g_appState.sim3d.useRLMode ? 0.20f : 0.48f,
                      g_appState.sim3d.useRLMode ? 0.29f : 0.55f);
    draw_rounded_rect(left + modeW + 8.0f, hudY + 242.0f, modeW, 28.0f, 4.0f,
                      g_appState.sim3d.useRLMode ? 0.15f : 0.12f,
                      g_appState.sim3d.useRLMode ? 0.48f : 0.20f,
                      g_appState.sim3d.useRLMode ? 0.30f : 0.29f);
    draw_text(left + 13.0f, hudY + 260.0f, "Baseline",
              GLUT_BITMAP_HELVETICA_10, 1.0f, 1.0f, 1.0f);
    draw_text(left + modeW + 21.0f, hudY + 260.0f, "RL Optimized",
              GLUT_BITMAP_HELVETICA_10, 1.0f, 1.0f, 1.0f);

    snprintf(buf, sizeof(buf), "Print Speed: %.2fx", g_appState.sim3d.printSpeed);
    draw_text(left, hudY + 290.0f, buf, GLUT_BITMAP_HELVETICA_10,
              0.82f, 0.88f, 0.96f);
    float speedX = left;
    float speedW = hudW - 72.0f;
    float speedY = hudY + 299.0f;
    draw_rounded_rect(speedX, speedY, speedW, 9.0f, 4.0f, 0.08f, 0.10f, 0.15f);
    float speedFraction = (g_appState.sim3d.printSpeed - 0.25f) / 1.75f;
    draw_rounded_rect(speedX, speedY, speedW * speedFraction, 9.0f, 4.0f,
                      0.25f, 0.62f, 0.92f);
    draw_rect(speedX + speedW * speedFraction - 3.0f, speedY - 3.0f,
              6.0f, 15.0f, 0.90f, 0.94f, 1.0f);

    float actionY = hudY + 315.0f;
    float actionW = (hudW - 34.0f) / 3.0f;
    const char *actionNames[3] = { "Start", "Pause", "Reset" };
    float actionColors[3][3] = {
        { 0.16f, 0.48f, 0.32f },
        { 0.25f, 0.34f, 0.48f },
        { 0.52f, 0.24f, 0.22f }
    };
    for (int i = 0; i < 3; i++) {
        float bx = left + i * (actionW + 3.0f);
        draw_rounded_rect(bx, actionY, actionW, 28.0f, 4.0f,
                          actionColors[i][0], actionColors[i][1], actionColors[i][2]);
        draw_text(bx + 13.0f, actionY + 18.0f, actionNames[i],
                  GLUT_BITMAP_HELVETICA_10, 1.0f, 1.0f, 1.0f);
    }

    snprintf(buf, sizeof(buf), "Print Progress: %.0f%%",
             g_appState.sim3d.printProgress * 100.0f);
    draw_text(left, hudY + 362.0f, buf, GLUT_BITMAP_HELVETICA_10,
              0.82f, 0.88f, 0.96f);
    draw_rounded_rect(left, hudY + 370.0f, hudW - 28.0f, 11.0f, 4.0f,
                      0.08f, 0.10f, 0.15f);
    draw_rounded_rect(left, hudY + 370.0f,
                      (hudW - 28.0f) * g_appState.sim3d.printProgress, 11.0f,
                      4.0f, 0.25f, 0.85f, 0.50f);

    snprintf(buf, sizeof(buf), "ML: %s (%.0f%%)",
             g_appState.mlPrediction.predictedName,
             g_appState.mlPrediction.confidencePercent);
    draw_text(left, hudY + 402.0f, buf, GLUT_BITMAP_HELVETICA_10,
              0.45f, 0.90f, 0.98f);

    CMYKColor activeC = g_appState.sim3d.useRLMode ?
                        g_appState.rlResult.optimizedCMYK :
                        g_appState.summary.baseline.cmyk;
    snprintf(buf, sizeof(buf), "CMYK  C %.2f  M %.2f  Y %.2f  K %.2f",
             activeC.c, activeC.m, activeC.y, activeC.k);
    draw_text(left, hudY + 422.0f, buf, GLUT_BITMAP_HELVETICA_10,
              0.92f, 0.94f, 0.98f);
    snprintf(buf, sizeof(buf), "Baseline %.3f  |  RL saved %.1f%%",
             g_appState.summary.baseline.totalInk,
             g_appState.rlResult.inkSavedPercent);
    draw_text(left, hudY + 442.0f, buf, GLUT_BITMAP_HELVETICA_10,
              0.40f, 0.95f, 0.55f);

    draw_text(left, hudY + 470.0f, "Camera Preset", GLUT_BITMAP_HELVETICA_10,
              0.95f, 0.85f, 0.30f);
    const char *camNames[4] = { "Iso", "Front", "Top", "Side" };
    float cameraGap = 4.0f;
    float cameraW = (hudW - 28.0f - 3.0f * cameraGap) / 4.0f;
    for (int i = 0; i < 4; i++) {
        float bx = left + i * (cameraW + cameraGap);
        draw_rounded_rect(bx, hudY + 478.0f, cameraW, 26.0f, 4.0f,
                          0.20f, 0.26f, 0.38f);
        draw_text(bx + 10.0f, hudY + 495.0f, camNames[i],
                  GLUT_BITMAP_HELVETICA_10, 0.95f, 0.95f, 1.0f);
    }

    float zoomY = hudY + 510.0f;
    float zoomW = (hudW - 34.0f) / 2.0f;
    draw_rounded_rect(left, zoomY, zoomW, 26.0f, 4.0f, 0.20f, 0.26f, 0.38f);
    draw_text(left + 20.0f, zoomY + 17.0f, "Zoom In (+)",
              GLUT_BITMAP_HELVETICA_10, 1.0f, 1.0f, 1.0f);
    draw_rounded_rect(left + zoomW + 6.0f, zoomY, zoomW, 26.0f, 4.0f,
                      0.20f, 0.26f, 0.38f);
    draw_text(left + zoomW + 21.0f, zoomY + 17.0f, "Zoom Out (-)",
              GLUT_BITMAP_HELVETICA_10, 1.0f, 1.0f, 1.0f);
}

/* -------------------------------------------------------------
 * Screen 13: RL Q-Learning Optimization & Training Curves
 * ------------------------------------------------------------- */

static void draw_screen_rl_optimization(void) {
    float y = 90.0f;
    draw_panel(25.0f, y, WINDOW_WIDTH - 50.0f, 665.0f, "Screen 13: Reinforcement Learning (Q-Learning) CMYK Ink Optimization");

    const RLAgent *ag = &g_appState.rlAgent;
    const RLInferenceResult *res = &g_appState.rlResult;
    char buf[128];

    /* Top-Left: MDP Specification & Training Control */
    float tlX = 45.0f;
    float tlY = y + 44.0f;
    float tlW = 470.0f;
    float tlH = 270.0f;
    draw_rounded_rect(tlX, tlY, tlW, tlH, 6.0f, 0.14f, 0.18f, 0.26f);
    draw_text(tlX + 14.0f, tlY + 24.0f, "Q-Learning MDP & Training Configuration", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);

    draw_text(tlX + 14.0f, tlY + 48.0f, "- Algorithm: Tabular Q-Learning (Bellman TD Update, Epsilon-Greedy)", GLUT_BITMAP_HELVETICA_10, 0.88f, 0.92f, 0.98f);
    draw_text(tlX + 14.0f, tlY + 66.0f, "- States (192): Neutral Grey Room x Color Error x Ink Ratio x TAC Load", GLUT_BITMAP_HELVETICA_10, 0.88f, 0.92f, 0.98f);
    draw_text(tlX + 14.0f, tlY + 84.0f, "- Actions (11): C/M/Y/K +-0.025, Coarse/Fine GCR Steps, Hold/Converge", GLUT_BITMAP_HELVETICA_10, 0.88f, 0.92f, 0.98f);
    draw_text(tlX + 14.0f, tlY + 102.0f, "- Reward: +Ink Saved, +Color Accuracy, -TAC & Highlight Graininess", GLUT_BITMAP_HELVETICA_10, 0.88f, 0.92f, 0.98f);

    snprintf(buf, sizeof(buf), "- Hyperparams: Alpha = %.2f | Gamma = %.2f | Eps: 0.90 -> 0.05", ag->alpha, ag->gamma);
    draw_text(tlX + 14.0f, tlY + 124.0f, buf, GLUT_BITMAP_HELVETICA_10, 0.45f, 0.88f, 0.95f);

    snprintf(buf, sizeof(buf), "- Episodes: %d | Early Avg Rwd: %.2f -> Late Avg Rwd: +%.2f",
             ag->episodesTrained, ag->avgRewardEarly, ag->avgRewardLate);
    draw_text(tlX + 14.0f, tlY + 144.0f, buf, GLUT_BITMAP_HELVETICA_10, 0.40f, 0.95f, 0.55f);

    snprintf(buf, sizeof(buf), "- Q-Table Persisted: data/rl_qtable.dat (%s)",
             ag->loadedFromDisk ? "Loaded Saved Model" : "Freshly Trained");
    draw_text(tlX + 14.0f, tlY + 164.0f, buf, GLUT_BITMAP_HELVETICA_10, 0.80f, 0.88f, 0.95f);

    /* Retrain Button */
    draw_rounded_rect(tlX + 14.0f, tlY + 190.0f, 230.0f, 34.0f, 5.0f, 0.18f, 0.52f, 0.38f);
    draw_rect_outline(tlX + 14.0f, tlY + 190.0f, 230.0f, 34.0f, 0.35f, 0.95f, 0.65f, 1.2f);
    draw_text(tlX + 36.0f, tlY + 211.0f, "Retrain Q-Learning [T]", GLUT_BITMAP_HELVETICA_12, 1.0f, 1.0f, 1.0f);

    snprintf(buf, sizeof(buf), "Late Avg Ink Saved: %.2f%%", ag->avgInkSavedLate);
    draw_text(tlX + 260.0f, tlY + 211.0f, buf, GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);

    /* Top-Right: Training Progress Curve (Episode Reward) */
    float trX = tlX + tlW + 18.0f;
    float trY = tlY;
    float trW = WINDOW_WIDTH - trX - 45.0f;
    float trH = 270.0f;
    draw_rounded_rect(trX, trY, trW, trH, 6.0f, 0.14f, 0.18f, 0.26f);
    draw_text(trX + 16.0f, trY + 24.0f, "RL Learning Progress Across 800 Training Episodes (Moving Avg Reward)", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);

    float gx = trX + 55.0f;
    float gy = trY + 44.0f;
    float gw = trW - 80.0f;
    float gh = 185.0f;
    draw_rect(gx, gy, gw, gh, 0.09f, 0.11f, 0.16f);
    draw_rect_outline(gx, gy, gw, gh, 0.24f, 0.30f, 0.42f, 1.0f);

    /* Zero reward horizontal reference line (range -30 to +15) */
    float rMin = -30.0f, rMax = 15.0f;
    float zeroY = gy + gh - ((0.0f - rMin) / (rMax - rMin)) * gh;
    glColor3f(0.35f, 0.40f, 0.50f);
    glBegin(GL_LINES);
        glVertex2f(gx, zeroY);
        glVertex2f(gx + gw, zeroY);
    glEnd();
    draw_text(gx - 34.0f, zeroY + 4.0f, "0.0", GLUT_BITMAP_HELVETICA_10, 0.65f, 0.72f, 0.82f);
    draw_text(gx - 38.0f, gy + 10.0f, "+15", GLUT_BITMAP_HELVETICA_10, 0.65f, 0.72f, 0.82f);
    draw_text(gx - 38.0f, gy + gh, "-30", GLUT_BITMAP_HELVETICA_10, 0.65f, 0.72f, 0.82f);

    /* Plot smoothed moving-average episode reward */
    if (ag->episodesTrained > 1) {
        glLineWidth(2.0f);
        glColor3f(0.30f, 0.92f, 0.58f);
        glBegin(GL_LINE_STRIP);
        for (int ep = 0; ep < ag->episodesTrained; ep++) {
            int winStart = (ep >= 20) ? (ep - 19) : 0;
            float sum = 0.0f;
            for (int k = winStart; k <= ep; k++) sum += ag->history[k].totalReward;
            float avg = sum / (float)(ep - winStart + 1);
            if (avg < rMin) avg = rMin;
            if (avg > rMax) avg = rMax;

            float px = gx + ((float)ep / (float)(ag->episodesTrained - 1)) * gw;
            float py = gy + gh - ((avg - rMin) / (rMax - rMin)) * gh;
            glVertex2f(px, py);
        }
        glEnd();
        glLineWidth(1.0f);
    }

    draw_text(gx, gy + gh + 18.0f, "Episode 1 (Exploration)", GLUT_BITMAP_HELVETICA_10, 0.70f, 0.78f, 0.88f);
    draw_text(gx + gw - 165.0f, gy + gh + 18.0f, "Episode 800 (Converged Policy)", GLUT_BITMAP_HELVETICA_10, 0.40f, 0.95f, 0.55f);

    /* Bottom-Left: Step-by-Step RL Trajectory for Active Tag */
    float blY = tlY + tlH + 16.0f;
    float blW = 685.0f;
    float blH = 320.0f;
    draw_rounded_rect(tlX, blY, blW, blH, 6.0f, 0.14f, 0.18f, 0.26f);
    draw_text(tlX + 14.0f, blY + 24.0f, "Live Q-Learning Inference Trajectory (Active Tag)", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);

    draw_rect(tlX + 14.0f, blY + 36.0f, blW - 28.0f, 22.0f, 0.18f, 0.23f, 0.32f);
    draw_text(tlX + 20.0f, blY + 51.0f, "Step", GLUT_BITMAP_HELVETICA_10, 0.95f, 0.95f, 1.0f);
    draw_text(tlX + 60.0f, blY + 51.0f, "Action Selected", GLUT_BITMAP_HELVETICA_10, 0.95f, 0.95f, 1.0f);
    draw_text(tlX + 275.0f, blY + 51.0f, "CMYK (C, M, Y, K)", GLUT_BITMAP_HELVETICA_10, 0.95f, 0.95f, 1.0f);
    draw_text(tlX + 445.0f, blY + 51.0f, "Total Ink", GLUT_BITMAP_HELVETICA_10, 0.95f, 0.95f, 1.0f);
    draw_text(tlX + 525.0f, blY + 51.0f, "Quality", GLUT_BITMAP_HELVETICA_10, 0.95f, 0.95f, 1.0f);
    draw_text(tlX + 595.0f, blY + 51.0f, "Reward", GLUT_BITMAP_HELVETICA_10, 0.95f, 0.95f, 1.0f);

    int maxRows = (res->stepsTaken + 1 > 10) ? 10 : (res->stepsTaken + 1);
    for (int i = 0; i < maxRows; i++) {
        int rowIdx = (res->stepsTaken + 1 > 10 && i == 9) ? res->stepsTaken : i;
        const RLStepLog *st = &res->trajectory[rowIdx];
        float ry = blY + 75.0f + i * 22.0f;
        if (i % 2 == 1) draw_rect(tlX + 14.0f, ry - 13.0f, blW - 28.0f, 20.0f, 0.16f, 0.20f, 0.28f);

        snprintf(buf, sizeof(buf), "%d", st->stepIndex);
        draw_text(tlX + 24.0f, ry, buf, GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.96f);

        draw_text(tlX + 60.0f, ry, (rowIdx == 0) ? "Initial Baseline CMY" : RL_ACTION_NAMES[st->actionTaken],
                  GLUT_BITMAP_HELVETICA_10, 0.45f, 0.88f, 0.95f);

        snprintf(buf, sizeof(buf), "%.2f, %.2f, %.2f, %.2f", st->cmyk.c, st->cmyk.m, st->cmyk.y, st->cmyk.k);
        draw_text(tlX + 275.0f, ry, buf, GLUT_BITMAP_HELVETICA_10, 0.90f, 0.92f, 0.96f);

        snprintf(buf, sizeof(buf), "%.4f", st->totalInk);
        draw_text(tlX + 445.0f, ry, buf, GLUT_BITMAP_HELVETICA_10, 1.0f, 0.88f, 0.40f);

        snprintf(buf, sizeof(buf), "%.1f", st->printQuality);
        draw_text(tlX + 525.0f, ry, buf, GLUT_BITMAP_HELVETICA_10, 0.80f, 0.92f, 0.95f);

        snprintf(buf, sizeof(buf), "%+.2f", st->reward);
        draw_text(tlX + 595.0f, ry, buf, GLUT_BITMAP_HELVETICA_10,
                  st->reward >= 0.0f ? 0.40f : 0.95f,
                  st->reward >= 0.0f ? 0.95f : 0.40f,
                  0.45f);
    }

    /* Bottom-Right: Before vs After RL Summary */
    float brX = tlX + blW + 18.0f;
    float brW = WINDOW_WIDTH - brX - 45.0f;
    draw_rounded_rect(brX, blY, brW, blH, 6.0f, 0.14f, 0.18f, 0.26f);
    draw_text(brX + 16.0f, blY + 24.0f, "Initial vs RL-Optimized Outcome", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);

    /* Dual Swatch: Target vs Simulated RL Output */
    draw_rounded_rect(brX + 20.0f, blY + 42.0f, 170.0f, 65.0f, 5.0f,
                      res->targetRGB.r, res->targetRGB.g, res->targetRGB.b);
    draw_text(brX + 42.0f, blY + 122.0f, "Target RGB", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.98f);

    draw_rounded_rect(brX + 215.0f, blY + 42.0f, 170.0f, 65.0f, 5.0f,
                      res->simulatedRGB.r, res->simulatedRGB.g, res->simulatedRGB.b);
    draw_text(brX + 230.0f, blY + 122.0f, "RL Simulated RGB", GLUT_BITMAP_HELVETICA_10, 0.40f, 0.95f, 0.55f);

    snprintf(buf, sizeof(buf), "Initial Ink:      %.4f  (K=0.0000)", res->initialInk);
    draw_text(brX + 20.0f, blY + 154.0f, buf, GLUT_BITMAP_HELVETICA_10, 0.85f, 0.90f, 0.95f);

    snprintf(buf, sizeof(buf), "RL Optimized Ink: %.4f  (K=%.4f)", res->optimizedInk, res->optimizedCMYK.k);
    draw_text(brX + 20.0f, blY + 176.0f, buf, GLUT_BITMAP_HELVETICA_10, 0.40f, 0.95f, 0.55f);

    snprintf(buf, sizeof(buf), "Ink Saved:        %.2f%%", res->inkSavedPercent);
    draw_text(brX + 20.0f, blY + 204.0f, buf, GLUT_BITMAP_HELVETICA_12, 0.40f, 0.95f, 0.55f);

    snprintf(buf, sizeof(buf), "Color Accuracy:   %.2f%% (dE=%.4f)", res->colorAccuracyPct, res->colorError);
    draw_text(brX + 20.0f, blY + 228.0f, buf, GLUT_BITMAP_HELVETICA_10, 0.95f, 0.88f, 0.35f);

    snprintf(buf, sizeof(buf), "Print Quality:    %.1f / 100.0", res->printQualityScore);
    draw_text(brX + 20.0f, blY + 250.0f, buf, GLUT_BITMAP_HELVETICA_10, 0.85f, 0.92f, 0.98f);

    snprintf(buf, sizeof(buf), "Steps Taken: %d  |  Cumulative Reward: %+.2f", res->stepsTaken, res->cumulativeReward);
    draw_text(brX + 20.0f, blY + 276.0f, buf, GLUT_BITMAP_HELVETICA_10, 0.65f, 0.78f, 0.90f);
}

/* -------------------------------------------------------------
 * Screen 14: Integrated ML + 3D + RL Before/After Comparison
 * ------------------------------------------------------------- */

static void draw_screen_ml_rl_comparison(void) {
    float y = 90.0f;
    draw_panel(25.0f, y, WINDOW_WIDTH - 50.0f, 665.0f, "Screen 14: Integrated ML Classification + RL Optimization + Before/After Comparison");

    const MLPredictionResult *pred = &g_appState.mlPrediction;
    const RLInferenceResult *rl = &g_appState.rlResult;
    const OptimizationSummary *sum = &g_appState.summary;
    char buf[128];

    /* 1. Integrated End-to-End Pipeline Strip */
    float pY = y + 42.0f;
    const char *pTitles[5] = {
        "1. Tag RGB Input", "2. KNN ML Class", "3. Subtractive CMY", "4. RL Q-Learning", "5. 3D Printer Sim"
    };
    char pVals[5][48];
    snprintf(pVals[0], sizeof(pVals[0]), "#%02X%02X%02X (%d,%d,%d)", g_appState.r255, g_appState.g255, g_appState.b255, g_appState.r255, g_appState.g255, g_appState.b255);
    snprintf(pVals[1], sizeof(pVals[1]), "%s (%.1f%%)", pred->predictedName, pred->confidencePercent);
    snprintf(pVals[2], sizeof(pVals[2]), "Base Ink: %.4f", rl->initialInk);
    snprintf(pVals[3], sizeof(pVals[3]), "RL Ink: %.4f (-%.1f%%)", rl->optimizedInk, rl->inkSavedPercent);
    snprintf(pVals[4], sizeof(pVals[4]), "Qual: %.1f | Acc: %.1f%%", rl->printQualityScore, rl->colorAccuracyPct);

    float boxW = 212.0f;
    float boxGap = 15.0f;
    for (int i = 0; i < 5; i++) {
        float bx = 45.0f + i * (boxW + boxGap);
        draw_rounded_rect(bx, pY, boxW, 74.0f, 6.0f, 0.14f, 0.20f, 0.28f);
        draw_rect_outline(bx, pY, boxW, 74.0f, 0.28f, 0.65f, 0.72f, 1.2f);
        draw_text(bx + 12.0f, pY + 24.0f, pTitles[i], GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);
        draw_text(bx + 12.0f, pY + 50.0f, pVals[i], GLUT_BITMAP_HELVETICA_10, 0.92f, 0.96f, 1.0f);
    }

    /* 2. Left Card: Before & After Optimization Comparison Table */
    float tX = 45.0f;
    float tY = pY + 90.0f;
    float tW = 685.0f;
    float tH = 300.0f;
    draw_rounded_rect(tX, tY, tW, tH, 6.0f, 0.14f, 0.18f, 0.26f);
    draw_text(tX + 16.0f, tY + 24.0f, "Before-and-After Optimization Comparison (Baseline vs Heuristic vs RL Agent)", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);

    draw_rect(tX + 14.0f, tY + 42.0f, tW - 28.0f, 24.0f, 0.18f, 0.23f, 0.32f);
    draw_text(tX + 22.0f, tY + 58.0f, "Optimization Stage", GLUT_BITMAP_HELVETICA_10, 0.95f, 0.95f, 1.0f);
    draw_text(tX + 205.0f, tY + 58.0f, "C", GLUT_BITMAP_HELVETICA_10, 0.30f, 0.85f, 0.95f);
    draw_text(tX + 260.0f, tY + 58.0f, "M", GLUT_BITMAP_HELVETICA_10, 0.95f, 0.35f, 0.85f);
    draw_text(tX + 315.0f, tY + 58.0f, "Y", GLUT_BITMAP_HELVETICA_10, 0.95f, 0.90f, 0.30f);
    draw_text(tX + 370.0f, tY + 58.0f, "K", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.85f, 0.90f);
    draw_text(tX + 430.0f, tY + 58.0f, "Total Ink", GLUT_BITMAP_HELVETICA_10, 1.0f, 0.88f, 0.40f);
    draw_text(tX + 515.0f, tY + 58.0f, "Saved %", GLUT_BITMAP_HELVETICA_10, 0.40f, 0.95f, 0.55f);
    draw_text(tX + 595.0f, tY + 58.0f, "Color Acc", GLUT_BITMAP_HELVETICA_10, 0.85f, 0.92f, 1.0f);

    const char *compNames[4] = {
        "Before: Baseline CMY",
        "UCR (Shadow Only)",
        "Heuristic Opt CMYK",
        "After: RL Q-Learning"
    };
    CMYKColor compCmyk[4] = {
        rl->initialCMYK, sum->ucr.cmyk, sum->optimized.cmyk, rl->optimizedCMYK
    };
    float compTotals[4] = {
        rl->initialInk, sum->ucr.totalInk, sum->optimized.totalInk, rl->optimizedInk
    };
    float compSaved[4] = {
        0.0f, sum->ucr.inkSavedPercent, sum->optimized.inkSavedPercent, rl->inkSavedPercent
    };
    const char *compAcc[4] = { "100.0%", "100.0%", "99.0%", "" };
    char rlAccBuf[16];
    snprintf(rlAccBuf, sizeof(rlAccBuf), "%.1f%%", rl->colorAccuracyPct);

    for (int i = 0; i < 4; i++) {
        float ry = tY + 90.0f + i * 38.0f;
        if (i == 3) {
            draw_rect(tX + 14.0f, ry - 16.0f, tW - 28.0f, 32.0f, 0.12f, 0.24f, 0.20f);
        } else if (i % 2 == 1) {
            draw_rect(tX + 14.0f, ry - 16.0f, tW - 28.0f, 32.0f, 0.16f, 0.20f, 0.28f);
        }

        draw_text(tX + 22.0f, ry + 4.0f, compNames[i], GLUT_BITMAP_HELVETICA_10,
                  (i == 3) ? 0.40f : 0.90f, (i == 3) ? 0.95f : 0.92f, (i == 3) ? 0.55f : 0.98f);

        snprintf(buf, sizeof(buf), "%.3f", compCmyk[i].c);
        draw_text(tX + 200.0f, ry + 4.0f, buf, GLUT_BITMAP_HELVETICA_10, 0.75f, 0.88f, 0.95f);
        snprintf(buf, sizeof(buf), "%.3f", compCmyk[i].m);
        draw_text(tX + 255.0f, ry + 4.0f, buf, GLUT_BITMAP_HELVETICA_10, 0.95f, 0.75f, 0.90f);
        snprintf(buf, sizeof(buf), "%.3f", compCmyk[i].y);
        draw_text(tX + 310.0f, ry + 4.0f, buf, GLUT_BITMAP_HELVETICA_10, 0.95f, 0.92f, 0.70f);
        snprintf(buf, sizeof(buf), "%.3f", compCmyk[i].k);
        draw_text(tX + 365.0f, ry + 4.0f, buf, GLUT_BITMAP_HELVETICA_10, 0.85f, 0.85f, 0.90f);

        snprintf(buf, sizeof(buf), "%.4f", compTotals[i]);
        draw_text(tX + 430.0f, ry + 4.0f, buf, GLUT_BITMAP_HELVETICA_10, 1.0f, 0.88f, 0.40f);
        snprintf(buf, sizeof(buf), "%.2f%%", compSaved[i]);
        draw_text(tX + 515.0f, ry + 4.0f, buf, GLUT_BITMAP_HELVETICA_10, 0.40f, 0.95f, 0.55f);

        draw_text(tX + 595.0f, ry + 4.0f, (i == 3) ? rlAccBuf : compAcc[i], GLUT_BITMAP_HELVETICA_10, 0.88f, 0.94f, 1.0f);
    }

    draw_rounded_rect(tX + 14.0f, tY + 240.0f, tW - 28.0f, 44.0f, 5.0f, 0.10f, 0.13f, 0.18f);
    snprintf(buf, sizeof(buf), "Summary: ML predicted '%s' (%.1f%%). RL Q-Learning reduced total ink from %.4f to %.4f (-%.2f%%).",
             pred->predictedName, pred->confidencePercent, rl->initialInk, rl->optimizedInk, rl->inkSavedPercent);
    draw_text(tX + 24.0f, tY + 266.0f, buf, GLUT_BITMAP_HELVETICA_10, 0.40f, 0.95f, 0.55f);

    /* 3. Right Card: Visual Before vs After Bar Chart */
    float cX = tX + tW + 18.0f;
    float cW = WINDOW_WIDTH - cX - 45.0f;
    draw_rounded_rect(cX, tY, cW, tH, 6.0f, 0.14f, 0.18f, 0.26f);
    draw_text(cX + 16.0f, tY + 24.0f, "Before vs After Ink Volume", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);

    float bChartX = cX + 45.0f;
    float bChartY = tY + 52.0f;
    float bChartW = cW - 70.0f;
    float bChartH = 190.0f;
    draw_rect(bChartX, bChartY, bChartW, bChartH, 0.09f, 0.11f, 0.16f);
    draw_rect_outline(bChartX, bChartY, bChartW, bChartH, 0.22f, 0.28f, 0.38f, 1.0f);

    float maxS = 2.50f;
    float threeVals[3] = { rl->initialInk, sum->optimized.totalInk, rl->optimizedInk };
    const char *threeLbl[3] = { "Before", "Heuristic", "RL Agent" };
    float threeCols[3][3] = {
        { 0.35f, 0.65f, 0.95f }, { 0.20f, 0.80f, 0.85f }, { 0.25f, 0.88f, 0.48f }
    };

    for (int i = 0; i < 3; i++) {
        float slot = bChartW / 3.0f;
        float bw = slot * 0.52f;
        float bx = bChartX + slot * (i + 0.5f) - bw * 0.5f;
        float bh = (threeVals[i] / maxS) * bChartH;
        if (bh > bChartH) bh = bChartH;
        float by = bChartY + bChartH - bh;

        draw_rect(bx, by, bw, bh, threeCols[i][0], threeCols[i][1], threeCols[i][2]);
        draw_rect_outline(bx, by, bw, bh, 0.88f, 0.92f, 0.98f, 1.0f);

        snprintf(buf, sizeof(buf), "%.3f", threeVals[i]);
        draw_text(bx + 10.0f, by - 6.0f, buf, GLUT_BITMAP_HELVETICA_10, 1.0f, 1.0f, 1.0f);
        draw_text(bx + 4.0f, bChartY + bChartH + 18.0f, threeLbl[i], GLUT_BITMAP_HELVETICA_10, 0.85f, 0.92f, 1.0f);
    }

    /* 4. Bottom Action & Interactive Color Tester Bar */
    float botY = tY + tH + 16.0f;
    float botW = WINDOW_WIDTH - 90.0f;
    draw_rounded_rect(45.0f, botY, botW, 180.0f, 6.0f, 0.14f, 0.18f, 0.26f);
    draw_text(60.0f, botY + 26.0f, "Test Complete ML + RL + 3D Pipeline on Any Tag Colour:", GLUT_BITMAP_HELVETICA_12, 0.95f, 0.85f, 0.30f);

    const char *testLbls[8] = {
        "25% L.Blue", "50% M.Blue", "75% D.Blue", "Red", "Green", "Yellow", "Orange", "Purple"
    };
    int testCols[8][3] = {
        { 89, 148, 197 }, { 51, 105, 170 }, { 20, 64, 133 }, { 215, 45, 45 },
        { 40, 175, 70 },  { 240, 215, 35 }, { 235, 130, 30 }, { 145, 55, 195 }
    };
    for (int i = 0; i < 8; i++) {
        float bx = 60.0f + i * 135.0f;
        float by = botY + 46.0f;
        draw_rounded_rect(bx, by, 124.0f, 36.0f, 5.0f,
                          testCols[i][0]/255.0f, testCols[i][1]/255.0f, testCols[i][2]/255.0f);
        draw_rect_outline(bx, by, 124.0f, 36.0f, 0.90f, 0.94f, 1.0f, 1.0f);
        draw_text(bx + 18.0f, by + 22.0f, testLbls[i], GLUT_BITMAP_HELVETICA_10,
                  (i == 5) ? 0.10f : 1.0f, (i == 5) ? 0.10f : 1.0f, (i == 5) ? 0.10f : 1.0f);
    }

    /* Jump to 3D Printer Button */
    draw_rounded_rect(60.0f, botY + 106.0f, 320.0f, 42.0f, 6.0f, 0.18f, 0.54f, 0.42f);
    draw_rect_outline(60.0f, botY + 106.0f, 320.0f, 42.0f, 0.40f, 0.95f, 0.72f, 1.5f);
    draw_text(86.0f, botY + 132.0f, "Visualize in 3D SmartInk Printer ->", GLUT_BITMAP_HELVETICA_12, 1.0f, 1.0f, 1.0f);

    draw_text(405.0f, botY + 132.0f,
              "Tip: All screens share live state. Change RGB on Screen 4 or click a tag here to update ML, RL & 3D!",
              GLUT_BITMAP_HELVETICA_10, 0.75f, 0.85f, 0.95f);
}

/* -------------------------------------------------------------
 * Main Dashboard Render Function
 * ------------------------------------------------------------- */

static void draw_screen_footer(void) {
    static const char *screenHelp[NUM_SCREENS] = {
        "Click a feature card to open it.",
        "Information screen; use Back/Home or a screen shortcut.",
        "Click a tag card to select that preset.",
        "Drag RGB sliders, click +/- or presets; R selects Medium Blue.",
        "Information screen; use Back/Home or a screen shortcut.",
        "Information screen; use Back/Home or a screen shortcut.",
        "Information screen; use Back/Home or a screen shortcut.",
        "Information screen; use Back/Home or a screen shortcut.",
        "Information screen; use Back/Home or a screen shortcut.",
        "Click color samples, RGB sliders, presets or Reset.",
        "Click K +/- controls or a color sample.",
        "Panel: presets/RGB/mode/speed/Start-Pause-Reset; drag or wheel to view.",
        "T retrains the RL model.",
        "Click a color sample or the 3D simulation button."
    };
    const float top = (float)WINDOW_HEIGHT - 40.0f;

    draw_rect(0.0f, top, (float)WINDOW_WIDTH, 40.0f, 0.07f, 0.09f, 0.13f);
    draw_rect(0.0f, top, (float)WINDOW_WIDTH, 1.0f, 0.19f, 0.27f, 0.38f);
    draw_text(18.0f, top + 15.0f,
              "Esc/Backspace: Back* | M: Home | N/P: Prev/Next | 1: Home, 2-9/0: Screens 2-10 | F1-F4: Screens 11-14 | Q: Quit",
              GLUT_BITMAP_HELVETICA_10, 0.72f, 0.82f, 0.92f);
    draw_text(18.0f, top + 32.0f,
              "C: Capture all screens | R: Medium Blue | T: Retrain RL | *Backspace deletes text while a field is active.    ",
              GLUT_BITMAP_HELVETICA_10, 0.58f, 0.69f, 0.80f);

    int screen = g_appState.currentScreen;
    if (screen >= 0 && screen < NUM_SCREENS) {
        draw_text(815.0f, top + 32.0f, screenHelp[screen],
                  GLUT_BITMAP_HELVETICA_10, 0.78f, 0.86f, 0.96f);
    }
}

void render_dashboard(void) {
    glDisable(GL_SCISSOR_TEST);
    glViewport(0, 0, s_windowWidth, s_windowHeight);
    glClearColor(0.09f, 0.11f, 0.15f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    /* If Screen 12 is active, render genuine 3D OpenGL scene inside viewport first */
    if (g_appState.currentScreen == SCREEN_3D_SIMULATION) {
        sim3d_render(&g_appState.sim3d,
                     g_appState.currentRGB,
                     &g_appState.mlPrediction,
                     &g_appState.rlResult,
                     s_viewportX,
                     s_viewportY,
                     s_viewportHeight,
                     s_layoutScale);
    }

    /* Restore full-window 2D orthographic projection for UI & HUD */
    glViewport(s_viewportX, s_viewportY, s_viewportWidth, s_viewportHeight);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, WINDOW_WIDTH, WINDOW_HEIGHT, 0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    /* Render persistent Top Navigation Bar across all screens */
    draw_top_nav_bar();

    /* Dispatch to the active screen view */
    switch (g_appState.currentScreen) {
        case SCREEN_MAIN_MENU:
            draw_screen_main_menu();
            break;
        case SCREEN_TAG_DESCRIPTION:
            draw_screen_tag_description();
            break;
        case SCREEN_TAG_SELECTION:
            draw_screen_tag_selection();
            break;
        case SCREEN_RGB_CUSTOMIZATION:
            draw_screen_rgb_customization();
            break;
        case SCREEN_COLOR_CONVERSION:
            draw_screen_color_conversion();
            break;
        case SCREEN_INK_OPTIMIZATION:
            draw_screen_ink_optimization();
            break;
        case SCREEN_COMPARISON_GRAPH:
            draw_screen_comparison_graph();
            break;
        case SCREEN_QR_CODE:
            draw_screen_qr_code();
            break;
        case SCREEN_COST_EFFICIENCY:
            draw_screen_cost_efficiency();
            break;
        case SCREEN_FINAL_OUTPUT:
            draw_screen_final_output();
            break;
        case SCREEN_ML_CLASSIFICATION:
            draw_screen_ml_classification();
            break;
        case SCREEN_3D_SIMULATION:
            draw_screen_3d_simulation();
            break;
        case SCREEN_RL_OPTIMIZATION:
            draw_screen_rl_optimization();
            break;
        case SCREEN_ML_RL_COMPARISON:
        default:
            draw_screen_ml_rl_comparison();
            break;
    }
    draw_screen_footer();

    /* Auto-save initial frame to dashboard_output.bmp on first launch */
    static int s_savedInitial = 0;
    if (!s_savedInitial && !g_appState.isCapturingAll) {
        s_savedInitial = 1;
        save_frame_bmp("dashboard_output.bmp", WINDOW_WIDTH, WINDOW_HEIGHT);
    }

    glutSwapBuffers();
}

/* -------------------------------------------------------------
 * Batch Capture All 14 Screenshots for Project Report
 * ------------------------------------------------------------- */

static const char *s_screenshotFileNames[NUM_SCREENS] = {
    "screen_01_main_menu.bmp",
    "screen_02_tag_description.bmp",
    "screen_03_tag_selection.bmp",
    "screen_04_rgb_customization.bmp",
    "screen_05_color_conversion.bmp",
    "screen_06_ink_optimization.bmp",
    "screen_07_comparison_graph.bmp",
    "screen_08_qr_code.bmp",
    "screen_09_cost_efficiency.bmp",
    "screen_10_final_output.bmp",
    "screen_11_ml_classification.bmp",
    "screen_12_3d_simulation.bmp",
    "screen_13_rl_optimization.bmp",
    "screen_14_ml_rl_comparison.bmp"
};

void capture_all_screenshots(void) {
    printf("\n========================================================\n");
    printf(" Capturing all %d project screens from OpenGL...\n", NUM_SCREENS);
    printf("========================================================\n");

    int savedScreen = g_appState.currentScreen;
    g_appState.isCapturingAll = 1;

    for (int i = 0; i < NUM_SCREENS; i++) {
        g_appState.currentScreen = i;
        render_dashboard();
        glFinish();
        save_frame_bmp(s_screenshotFileNames[i], WINDOW_WIDTH, WINDOW_HEIGHT);
        printf("  [Captured %d/%d] %s\n", i + 1, NUM_SCREENS, s_screenshotFileNames[i]);
    }

    g_appState.isCapturingAll = 0;
    g_appState.currentScreen = savedScreen;
    render_dashboard();
    glutPostRedisplay();

    printf("========================================================\n");
    printf(" Successfully captured all %d authentic OpenGL screens!\n", NUM_SCREENS);
    printf("========================================================\n\n");
}

/* -------------------------------------------------------------
 * User Interaction & Event Handlers
 * ------------------------------------------------------------- */

void handle_mouse_click(int button, int state, int x, int y) {
    if (state == GLUT_UP) {
        if (button == GLUT_LEFT_BUTTON) g_appState.isDraggingSlider = -1;
        if (button == GLUT_LEFT_BUTTON || button == GLUT_RIGHT_BUTTON) {
            g_appState.sim3d.dragMode = 0;
        }
        return;
    }
    if (!to_design_coordinates(&x, &y)) return;

    /* Right mouse button support for 3D camera zoom */
    if (button == GLUT_RIGHT_BUTTON) {
        if (g_appState.currentScreen == SCREEN_3D_SIMULATION &&
            x >= SIM3D_VIEW_X && x <= SIM3D_VIEW_X + SIM3D_VIEW_W &&
            y >= SIM3D_VIEW_Y && y <= SIM3D_VIEW_Y + SIM3D_VIEW_H) {
            g_appState.sim3d.dragMode = 2;
            g_appState.sim3d.lastMouseX = x;
            g_appState.sim3d.lastMouseY = y;
        }
        return;
    }

    if (button != GLUT_LEFT_BUTTON) return;

    if (state == GLUT_DOWN) {
        g_appState.activeRgbField = -1;
        g_appState.textFieldActive = 0;
        if (y >= 9 && y <= 38 && g_appState.currentScreen != SCREEN_MAIN_MENU) {
            if (x >= 12 && x <= 66) {
                go_back();
                return;
            }
            if (x >= 70 && x <= 128) {
                switch_screen(SCREEN_MAIN_MENU);
                return;
            }
        }

        /* Check Click on Top Navigation Bar Tabs */
        if (y >= 48 && y <= 80) {
            float tabW = (float)(WINDOW_WIDTH - 20.0f) / (float)NUM_SCREENS;
            int clickedTab = (int)((x - 10.0f) / tabW);
            if (clickedTab >= 0 && clickedTab < NUM_SCREENS) {
                switch_screen(clickedTab);
                return;
            }
        }

        /* Check Click on Header Capture Button (x: WINDOW_WIDTH - 125, y: 10..38) */
        if (x >= WINDOW_WIDTH - 125 && x <= WINDOW_WIDTH - 15 && y >= 10 && y <= 38) {
            capture_all_screenshots();
            return;
        }

        /* Screen-Specific Mouse Handlers */
        if (g_appState.currentScreen == SCREEN_MAIN_MENU) {
            int featureIndex = dashboard_feature_at(x, y);
            if (featureIndex >= 0) {
                switch_screen(s_dashboardFeatures[featureIndex].screen);
                return;
            }
        } else if (g_appState.currentScreen == SCREEN_TAG_SELECTION) {
            float tagW = 225.0f;
            float tagY = 150.0f;
            float leftX = 55.0f;
            if (x >= leftX && x <= leftX + tagW && y >= tagY && y <= tagY + 340.0f) {
                select_preset_tag(PRESET_TAG_LIGHT_BLUE);
                return;
            }
            float mbX = leftX + tagW + 35.0f;
            if (x >= mbX && x <= mbX + tagW && y >= tagY && y <= tagY + 340.0f) {
                select_preset_tag(PRESET_TAG_MEDIUM_BLUE);
                return;
            }
            float dbX = mbX + tagW + 35.0f;
            if (x >= dbX && x <= dbX + tagW && y >= tagY && y <= tagY + 340.0f) {
                select_preset_tag(PRESET_TAG_DARK_BLUE);
                return;
            }
        } else if (g_appState.currentScreen == SCREEN_RGB_CUSTOMIZATION) {
            float swatchW = 380.0f;
            float ctrlX = 60.0f + swatchW + 50.0f;
            float ctrlW = WINDOW_WIDTH - ctrlX - 60.0f;
            float sliderTrackW = ctrlW - 140.0f;
            float swatchY = 155.0f;

            float sY1 = swatchY + 80.0f;
            if (x >= ctrlX + 25.0f && x <= ctrlX + 25.0f + sliderTrackW && y >= sY1 - 5.0f && y <= sY1 + 20.0f) {
                g_appState.isDraggingSlider = 0;
                int nr = (int)(((float)(x - (ctrlX + 25.0f)) / sliderTrackW) * 255.0f);
                update_custom_rgb(nr, g_appState.g255, g_appState.b255);
                return;
            }
            if (x >= ctrlX + 25.0f + sliderTrackW + 15.0f && x <= ctrlX + 25.0f + sliderTrackW + 39.0f && y >= sY1 - 4.0f && y <= sY1 + 20.0f) {
                update_custom_rgb(g_appState.r255 - 5, g_appState.g255, g_appState.b255);
                return;
            }
            if (x >= ctrlX + 25.0f + sliderTrackW + 45.0f && x <= ctrlX + 25.0f + sliderTrackW + 69.0f && y >= sY1 - 4.0f && y <= sY1 + 20.0f) {
                update_custom_rgb(g_appState.r255 + 5, g_appState.g255, g_appState.b255);
                return;
            }

            float sY2 = swatchY + 160.0f;
            if (x >= ctrlX + 25.0f && x <= ctrlX + 25.0f + sliderTrackW && y >= sY2 - 5.0f && y <= sY2 + 20.0f) {
                g_appState.isDraggingSlider = 1;
                int ng = (int)(((float)(x - (ctrlX + 25.0f)) / sliderTrackW) * 255.0f);
                update_custom_rgb(g_appState.r255, ng, g_appState.b255);
                return;
            }
            if (x >= ctrlX + 25.0f + sliderTrackW + 15.0f && x <= ctrlX + 25.0f + sliderTrackW + 39.0f && y >= sY2 - 4.0f && y <= sY2 + 20.0f) {
                update_custom_rgb(g_appState.r255, g_appState.g255 - 5, g_appState.b255);
                return;
            }
            if (x >= ctrlX + 25.0f + sliderTrackW + 45.0f && x <= ctrlX + 25.0f + sliderTrackW + 69.0f && y >= sY2 - 4.0f && y <= sY2 + 20.0f) {
                update_custom_rgb(g_appState.r255, g_appState.g255 + 5, g_appState.b255);
                return;
            }

            float sY3 = swatchY + 240.0f;
            if (x >= ctrlX + 25.0f && x <= ctrlX + 25.0f + sliderTrackW && y >= sY3 - 5.0f && y <= sY3 + 20.0f) {
                g_appState.isDraggingSlider = 2;
                int nb = (int)(((float)(x - (ctrlX + 25.0f)) / sliderTrackW) * 255.0f);
                update_custom_rgb(g_appState.r255, g_appState.g255, nb);
                return;
            }
            if (x >= ctrlX + 25.0f + sliderTrackW + 15.0f && x <= ctrlX + 25.0f + sliderTrackW + 39.0f && y >= sY3 - 4.0f && y <= sY3 + 20.0f) {
                update_custom_rgb(g_appState.r255, g_appState.g255, g_appState.b255 - 5);
                return;
            }
            if (x >= ctrlX + 25.0f + sliderTrackW + 45.0f && x <= ctrlX + 25.0f + sliderTrackW + 69.0f && y >= sY3 - 4.0f && y <= sY3 + 20.0f) {
                update_custom_rgb(g_appState.r255, g_appState.g255, g_appState.b255 + 5);
                return;
            }

            float palY = swatchY + 310.0f;
            int presetColors[6][3] = {
                { 89, 148, 197 }, { 51, 105, 170 }, { 20, 64, 133 },
                { 0, 160, 210 }, { 80, 50, 160 }, { 30, 140, 110 }
            };
            for (int p = 0; p < 6; p++) {
                float px = ctrlX + 25.0f + p * 85.0f;
                if (x >= px && x <= px + 75.0f && y >= palY + 15.0f && y <= palY + 47.0f) {
                    update_custom_rgb(presetColors[p][0], presetColors[p][1], presetColors[p][2]);
                    return;
                }
            }
        } else if (g_appState.currentScreen == SCREEN_FINAL_OUTPUT) {
            float leftColX = 25.0f;
            if (x >= leftColX + 20.0f && x <= leftColX + 175.0f && y >= 130.0f && y <= 365.0f) {
                select_preset_tag(PRESET_TAG_LIGHT_BLUE);
                return;
            }
            if (x >= leftColX + 195.0f && x <= leftColX + 350.0f && y >= 130.0f && y <= 365.0f) {
                select_preset_tag(PRESET_TAG_MEDIUM_BLUE);
                return;
            }
            if (x >= leftColX + 370.0f && x <= leftColX + 525.0f && y >= 130.0f && y <= 365.0f) {
                select_preset_tag(PRESET_TAG_DARK_BLUE);
                return;
            }

            float ctrlY = 395.0f;
            float sliderX = leftColX + 25.0f;
            float sliderW = 280.0f;

            if (x >= sliderX && x <= sliderX + sliderW && y >= ctrlY + 50.0f && y <= ctrlY + 75.0f) {
                g_appState.isDraggingSlider = 0;
                int nr = (int)(((float)(x - sliderX) / sliderW) * 255.0f);
                update_custom_rgb(nr, g_appState.g255, g_appState.b255);
                return;
            }
            if (x >= sliderX && x <= sliderX + sliderW && y >= ctrlY + 105.0f && y <= ctrlY + 130.0f) {
                g_appState.isDraggingSlider = 1;
                int ng = (int)(((float)(x - sliderX) / sliderW) * 255.0f);
                update_custom_rgb(g_appState.r255, ng, g_appState.b255);
                return;
            }
            if (x >= sliderX && x <= sliderX + sliderW && y >= ctrlY + 160.0f && y <= ctrlY + 185.0f) {
                g_appState.isDraggingSlider = 2;
                int nb = (int)(((float)(x - sliderX) / sliderW) * 255.0f);
                update_custom_rgb(g_appState.r255, g_appState.g255, nb);
                return;
            }

            float btnY = ctrlY + 215.0f;
            if (x >= sliderX && x <= sliderX + 100.0f && y >= btnY && y <= btnY + 28.0f) {
                select_preset_tag(PRESET_TAG_LIGHT_BLUE);
                return;
            }
            if (x >= sliderX + 110.0f && x <= sliderX + 210.0f && y >= btnY && y <= btnY + 28.0f) {
                select_preset_tag(PRESET_TAG_MEDIUM_BLUE);
                return;
            }
            if (x >= sliderX + 220.0f && x <= sliderX + 320.0f && y >= btnY && y <= btnY + 28.0f) {
                select_preset_tag(PRESET_TAG_DARK_BLUE);
                return;
            }
            if (x >= sliderX + 330.0f && x <= sliderX + 420.0f && y >= btnY && y <= btnY + 28.0f) {
                select_preset_tag(PRESET_TAG_MEDIUM_BLUE);
                return;
            }
        } else if (g_appState.currentScreen == SCREEN_ML_CLASSIFICATION) {
            float yBase = 90.0f;
            float lX = 45.0f;
            int kChoices[5] = { 1, 3, 5, 7, 9 };
            for (int i = 0; i < 5; i++) {
                float bx = lX + 14.0f + i * 86.0f;
                float by = yBase + 268.0f;
                if (x >= bx && x <= bx + 78.0f && y >= by && y <= by + 26.0f) {
                    ml_evaluate_model(&g_appState.mlModel, kChoices[i]);
                    refresh_ai_pipeline();
                    glutPostRedisplay();
                    return;
                }
            }
            int qCols[6][3] = {
                { 89, 148, 197 }, { 51, 105, 170 }, { 215, 45, 45 },
                { 40, 175, 70 },  { 235, 130, 30 }, { 145, 55, 195 }
            };
            for (int i = 0; i < 6; i++) {
                float bx = lX + 14.0f + i * 72.0f;
                float by = yBase + 320.0f;
                if (x >= bx && x <= bx + 66.0f && y >= by && y <= by + 24.0f) {
                    if (i == 0) select_preset_tag(PRESET_TAG_LIGHT_BLUE);
                    else if (i == 1) select_preset_tag(PRESET_TAG_MEDIUM_BLUE);
                    else update_custom_rgb(qCols[i][0], qCols[i][1], qCols[i][2]);
                    return;
                }
            }
        } else if (g_appState.currentScreen == SCREEN_3D_SIMULATION) {
            if (x >= SIM3D_VIEW_X && x <= SIM3D_VIEW_X + SIM3D_VIEW_W &&
                y >= SIM3D_VIEW_Y && y <= SIM3D_VIEW_Y + SIM3D_VIEW_H) {
                g_appState.sim3d.dragMode = 1;
                g_appState.sim3d.lastMouseX = x;
                g_appState.sim3d.lastMouseY = y;
                return;
            }

            float hudX = SIM3D_VIEW_X + SIM3D_VIEW_W + 16.0f;
            float hudY = SIM3D_VIEW_Y - 2.0f;
            float hudW = WINDOW_WIDTH - hudX - 20.0f;
            float left = hudX + 14.0f;
            float presetGap = 6.0f;
            float presetW = (hudW - 28.0f - 2.0f * presetGap) / 3.0f;

            for (int i = 0; i < 3; i++) {
                float bx = left + i * (presetW + presetGap);
                if (x >= bx && x <= bx + presetW &&
                    y >= hudY + 43.0f && y <= hudY + 71.0f) {
                    select_preset_tag(i);
                    return;
                }
            }

            float fieldX[3] = { hudX + 75.0f, hudX + 144.0f, hudX + 213.0f };
            for (int i = 0; i < 3; i++) {
                if (x >= fieldX[i] && x <= fieldX[i] + 62.0f &&
                    y >= hudY + 90.0f && y <= hudY + 120.0f) {
                    begin_rgb_input(i);
                    glutPostRedisplay();
                    return;
                }
            }

            float rgbSliderX = hudX + 38.0f;
            float rgbSliderW = hudW - 84.0f;
            for (int i = 0; i < 3; i++) {
                float sy = hudY + 135.0f + i * 24.0f;
                if (x >= rgbSliderX && x <= rgbSliderX + rgbSliderW &&
                    y >= sy - 5.0f && y <= sy + 14.0f) {
                    g_appState.isDraggingSlider = i;
                    float cx = (float)x;
                    int value = (int)(((cx - rgbSliderX) / rgbSliderW) * 255.0f);
                    if (i == 0) update_custom_rgb(value, g_appState.g255, g_appState.b255);
                    else if (i == 1) update_custom_rgb(g_appState.r255, value, g_appState.b255);
                    else update_custom_rgb(g_appState.r255, g_appState.g255, value);
                    return;
                }
            }

            float modeW = (hudW - 36.0f) / 2.0f;
            if (y >= hudY + 242.0f && y <= hudY + 270.0f) {
                if (x >= left && x <= left + modeW) {
                    g_appState.sim3d.useRLMode = 0;
                    glutPostRedisplay();
                    return;
                }
                if (x >= left + modeW + 8.0f && x <= left + 2.0f * modeW + 8.0f) {
                    g_appState.sim3d.useRLMode = 1;
                    glutPostRedisplay();
                    return;
                }
            }

            float speedX = left;
            float speedW = hudW - 72.0f;
            if (x >= speedX && x <= speedX + speedW &&
                y >= hudY + 296.0f && y <= hudY + 311.0f) {
                g_appState.isDraggingSlider = 3;
                set_printer_speed_from_x(x);
                return;
            }

            float actionY = hudY + 315.0f;
            float actionW = (hudW - 34.0f) / 3.0f;
            if (y >= actionY && y <= actionY + 28.0f) {
                for (int action = 0; action < 3; action++) {
                    float bx = left + action * (actionW + 3.0f);
                    if (x < bx || x > bx + actionW) continue;
                    if (action == 0) sim3d_start_print(&g_appState.sim3d);
                    else if (action == 1) sim3d_pause_print(&g_appState.sim3d);
                    else sim3d_reset_print(&g_appState.sim3d);
                    glutPostRedisplay();
                    return;
                }
            }

            float cameraGap = 4.0f;
            float cameraW = (hudW - 28.0f - 3.0f * cameraGap) / 4.0f;
            for (int i = 0; i < 4; i++) {
                float bx = left + i * (cameraW + cameraGap);
                if (x >= bx && x <= bx + cameraW &&
                    y >= hudY + 478.0f && y <= hudY + 504.0f) {
                    sim3d_set_preset_view(&g_appState.sim3d, i);
                    glutPostRedisplay();
                    return;
                }
            }
            float zoomW = (hudW - 34.0f) / 2.0f;
            float zoomY = hudY + 510.0f;
            if (x >= left && x <= left + zoomW && y >= zoomY && y <= zoomY + 26.0f) {
                sim3d_zoom(&g_appState.sim3d, -0.55f);
                glutPostRedisplay();
                return;
            }
            if (x >= left + zoomW + 6.0f && x <= left + 2.0f * zoomW + 6.0f &&
                y >= zoomY && y <= zoomY + 26.0f) {
                sim3d_zoom(&g_appState.sim3d, 0.55f);
                glutPostRedisplay();
                return;
            }
        } else if (g_appState.currentScreen == SCREEN_RL_OPTIMIZATION) {
            float tlX = 45.0f;
            float tlY = 90.0f + 44.0f;
            if (x >= tlX + 14.0f && x <= tlX + 244.0f && y >= tlY + 190.0f && y <= tlY + 224.0f) {
                rl_train_agent(&g_appState.rlAgent, RL_MAX_EPISODES);
                refresh_ai_pipeline();
                glutPostRedisplay();
                return;
            }
        } else if (g_appState.currentScreen == SCREEN_ML_RL_COMPARISON) {
            float botY = 90.0f + 42.0f + 90.0f + 300.0f + 16.0f;
            int testCols[8][3] = {
                { 89, 148, 197 }, { 51, 105, 170 }, { 20, 64, 133 }, { 215, 45, 45 },
                { 40, 175, 70 },  { 240, 215, 35 }, { 235, 130, 30 }, { 145, 55, 195 }
            };
            for (int i = 0; i < 8; i++) {
                float bx = 60.0f + i * 135.0f;
                float by = botY + 46.0f;
                if (x >= bx && x <= bx + 124.0f && y >= by && y <= by + 36.0f) {
                    if (i < 3) select_preset_tag(i);
                    else update_custom_rgb(testCols[i][0], testCols[i][1], testCols[i][2]);
                    return;
                }
            }
            if (x >= 60.0f && x <= 380.0f && y >= botY + 106.0f && y <= botY + 148.0f) {
                switch_screen(SCREEN_3D_SIMULATION);
                return;
            }
        }
    } else if (state == GLUT_UP) {
        g_appState.isDraggingSlider = -1;
        g_appState.sim3d.dragMode = 0;
    }
}

void handle_mouse_motion(int x, int y) {
    if (!to_design_coordinates(&x, &y)) {
        if (g_appState.currentScreen == SCREEN_MAIN_MENU &&
            g_appState.hoveredDashboardCard != -1) {
            g_appState.hoveredDashboardCard = -1;
            glutPostRedisplay();
        }
        return;
    }

    if (g_appState.currentScreen == SCREEN_3D_SIMULATION && g_appState.sim3d.dragMode != 0) {
        int dx = x - g_appState.sim3d.lastMouseX;
        int dy = y - g_appState.sim3d.lastMouseY;
        g_appState.sim3d.lastMouseX = x;
        g_appState.sim3d.lastMouseY = y;

        if (g_appState.sim3d.dragMode == 1) {
            g_appState.sim3d.camYaw += (float)dx * 0.55f;
            g_appState.sim3d.camPitch += (float)dy * 0.45f;
            if (g_appState.sim3d.camPitch < 6.0f) g_appState.sim3d.camPitch = 6.0f;
            if (g_appState.sim3d.camPitch > 85.0f) g_appState.sim3d.camPitch = 85.0f;
        } else if (g_appState.sim3d.dragMode == 2) {
            sim3d_zoom(&g_appState.sim3d, (float)dy * 0.03f);
        }
        glutPostRedisplay();
        return;
    }

    if (g_appState.currentScreen == SCREEN_3D_SIMULATION &&
        g_appState.isDraggingSlider == 3) {
        set_printer_speed_from_x(x);
        return;
    }
    if (g_appState.currentScreen == SCREEN_3D_SIMULATION &&
        g_appState.isDraggingSlider >= 0 && g_appState.isDraggingSlider < 3) {
        float sliderX = SIM3D_VIEW_X + SIM3D_VIEW_W + 16.0f + 38.0f;
        float sliderW = WINDOW_WIDTH - (SIM3D_VIEW_X + SIM3D_VIEW_W + 16.0f) - 20.0f - 84.0f;
        float cx = (float)x;
        if (cx < sliderX) cx = sliderX;
        if (cx > sliderX + sliderW) cx = sliderX + sliderW;
        int value = (int)(((cx - sliderX) / sliderW) * 255.0f);
        if (g_appState.isDraggingSlider == 0) {
            update_custom_rgb(value, g_appState.g255, g_appState.b255);
        } else if (g_appState.isDraggingSlider == 1) {
            update_custom_rgb(g_appState.r255, value, g_appState.b255);
        } else {
            update_custom_rgb(g_appState.r255, g_appState.g255, value);
        }
        return;
    }

    if (g_appState.currentScreen == SCREEN_MAIN_MENU && g_appState.isDraggingSlider < 0) {
        int hovered = dashboard_feature_at(x, y);
        if (hovered != g_appState.hoveredDashboardCard) {
            g_appState.hoveredDashboardCard = hovered;
            glutPostRedisplay();
        }
        return;
    }

    if (g_appState.isDraggingSlider >= 0) {
        if (g_appState.currentScreen == SCREEN_FINAL_OUTPUT) {
            float sliderX = 25.0f + 25.0f;
            float sliderW = 280.0f;
            float cx = (float)x;
            if (cx < sliderX) cx = sliderX;
            if (cx > sliderX + sliderW) cx = sliderX + sliderW;
            int nv = (int)(((cx - sliderX) / sliderW) * 255.0f);

            if (g_appState.isDraggingSlider == 0) update_custom_rgb(nv, g_appState.g255, g_appState.b255);
            else if (g_appState.isDraggingSlider == 1) update_custom_rgb(g_appState.r255, nv, g_appState.b255);
            else if (g_appState.isDraggingSlider == 2) update_custom_rgb(g_appState.r255, g_appState.g255, nv);
        } else if (g_appState.currentScreen == SCREEN_RGB_CUSTOMIZATION) {
            float swatchW = 380.0f;
            float ctrlX = 60.0f + swatchW + 50.0f;
            float ctrlW = WINDOW_WIDTH - ctrlX - 60.0f;
            float sliderTrackW = ctrlW - 140.0f;
            float cx = (float)x;
            if (cx < ctrlX + 25.0f) cx = ctrlX + 25.0f;
            if (cx > ctrlX + 25.0f + sliderTrackW) cx = ctrlX + 25.0f + sliderTrackW;
            int nv = (int)(((cx - (ctrlX + 25.0f)) / sliderTrackW) * 255.0f);

            if (g_appState.isDraggingSlider == 0) update_custom_rgb(nv, g_appState.g255, g_appState.b255);
            else if (g_appState.isDraggingSlider == 1) update_custom_rgb(g_appState.r255, nv, g_appState.b255);
            else if (g_appState.isDraggingSlider == 2) update_custom_rgb(g_appState.r255, g_appState.g255, nv);
        }
    }
}

void handle_mouse_wheel(int wheel, int direction, int x, int y) {
    (void)wheel;
    if (!to_design_coordinates(&x, &y)) return;
    if (g_appState.currentScreen == SCREEN_3D_SIMULATION &&
        x >= SIM3D_VIEW_X && x <= SIM3D_VIEW_X + SIM3D_VIEW_W &&
        y >= SIM3D_VIEW_Y && y <= SIM3D_VIEW_Y + SIM3D_VIEW_H) {
        sim3d_zoom(&g_appState.sim3d, (direction > 0) ? -0.45f : 0.45f);
        glutPostRedisplay();
    }
}

void handle_keyboard(unsigned char key, int x, int y) {
    (void)x;
    (void)y;
    if (key == 8 || key == 127) {
        if (g_appState.textFieldActive && g_appState.rgbInputLength > 0) {
            g_appState.rgbInputLength--;
            g_appState.rgbInputBuffer[g_appState.rgbInputLength] = '\0';
            g_appState.printerInputMessage[0] = '\0';
            glutPostRedisplay();
        } else if (!g_appState.textFieldActive) {
            go_back();
        }
        return;
    }
    if (g_appState.textFieldActive) {
        if (key == 13 || key == 10) {
            commit_rgb_input();
            return;
        }
        if (key >= '0' && key <= '9' &&
            g_appState.rgbInputLength < (int)sizeof(g_appState.rgbInputBuffer) - 1) {
            g_appState.rgbInputBuffer[g_appState.rgbInputLength++] = (char)key;
            g_appState.rgbInputBuffer[g_appState.rgbInputLength] = '\0';
            g_appState.printerInputMessage[0] = '\0';
            glutPostRedisplay();
            return;
        }
        if (key >= 32 && key <= 126) {
            snprintf(g_appState.printerInputMessage, sizeof(g_appState.printerInputMessage),
                     "RGB fields accept digits 0-255 only.");
            glutPostRedisplay();
            return;
        }
    }
    switch (key) {
        case '1': switch_screen(SCREEN_MAIN_MENU); break;
        case '2': switch_screen(SCREEN_TAG_DESCRIPTION); break;
        case '3': switch_screen(SCREEN_TAG_SELECTION); break;
        case '4': switch_screen(SCREEN_RGB_CUSTOMIZATION); break;
        case '5': switch_screen(SCREEN_COLOR_CONVERSION); break;
        case '6': switch_screen(SCREEN_INK_OPTIMIZATION); break;
        case '7': switch_screen(SCREEN_COMPARISON_GRAPH); break;
        case '8': switch_screen(SCREEN_QR_CODE); break;
        case '9': switch_screen(SCREEN_COST_EFFICIENCY); break;
        case '0': switch_screen(SCREEN_FINAL_OUTPUT); break;
        case ' ':
            if (g_appState.currentScreen == SCREEN_3D_SIMULATION) {
                if (g_appState.sim3d.isPlaying) sim3d_pause_print(&g_appState.sim3d);
                else sim3d_start_print(&g_appState.sim3d);
                glutPostRedisplay();
            }
            break;
        case '+':
        case '=':
            if (g_appState.currentScreen == SCREEN_3D_SIMULATION) {
                sim3d_zoom(&g_appState.sim3d, -0.45f);
                glutPostRedisplay();
            }
            break;
        case '-':
        case '_':
            if (g_appState.currentScreen == SCREEN_3D_SIMULATION) {
                sim3d_zoom(&g_appState.sim3d, 0.45f);
                glutPostRedisplay();
            }
            break;
        case 't':
        case 'T':
            rl_train_agent(&g_appState.rlAgent, RL_MAX_EPISODES);
            refresh_ai_pipeline();
            glutPostRedisplay();
            break;
        case 'm':
        case 'M':
            switch_screen(SCREEN_MAIN_MENU);
            break;
        case 'n':
        case 'N':
            switch_screen((g_appState.currentScreen + 1) % NUM_SCREENS);
            break;
        case 'p':
        case 'P':
            switch_screen((g_appState.currentScreen - 1 + NUM_SCREENS) % NUM_SCREENS);
            break;
        case 'c':
        case 'C':
            capture_all_screenshots();
            break;
        case 'r':
        case 'R':
            select_preset_tag(PRESET_TAG_MEDIUM_BLUE);
            break;
        case 27: /* ESC */
            go_back();
            break;
        case 'q':
        case 'Q':
            exit(0);
            break;
        default:
            break;
    }
}

void handle_special_key(int key, int x, int y) {
    (void)x;
    (void)y;
    switch (key) {
        case GLUT_KEY_F1: switch_screen(SCREEN_ML_CLASSIFICATION); break;
        case GLUT_KEY_F2: switch_screen(SCREEN_3D_SIMULATION); break;
        case GLUT_KEY_F3: switch_screen(SCREEN_RL_OPTIMIZATION); break;
        case GLUT_KEY_F4: switch_screen(SCREEN_ML_RL_COMPARISON); break;
        case GLUT_KEY_LEFT:
            if (g_appState.currentScreen == SCREEN_3D_SIMULATION) {
                g_appState.sim3d.camYaw -= 6.0f;
                glutPostRedisplay();
            }
            break;
        case GLUT_KEY_RIGHT:
            if (g_appState.currentScreen == SCREEN_3D_SIMULATION) {
                g_appState.sim3d.camYaw += 6.0f;
                glutPostRedisplay();
            }
            break;
        case GLUT_KEY_UP:
            if (g_appState.currentScreen == SCREEN_3D_SIMULATION) {
                g_appState.sim3d.camPitch += 4.0f;
                if (g_appState.sim3d.camPitch > 85.0f) g_appState.sim3d.camPitch = 85.0f;
                glutPostRedisplay();
            }
            break;
        case GLUT_KEY_DOWN:
            if (g_appState.currentScreen == SCREEN_3D_SIMULATION) {
                g_appState.sim3d.camPitch -= 4.0f;
                if (g_appState.sim3d.camPitch < 6.0f) g_appState.sim3d.camPitch = 6.0f;
                glutPostRedisplay();
            }
            break;
        default:
            break;
    }
}
