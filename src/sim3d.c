/**
 * SmartInk Tags - CMY/CMYK Ink Optimization
 * File: sim3d.c
 * Description: Genuine interactive 3D OpenGL implementation of the SmartInk
 *              flatbed industrial tag printer with perspective camera, lighting,
 *              materials, procedural textures, moving print head, CMYK cartridges,
 *              rotating rollers, and dynamic 3D extruded tag rendering.
 */

#include "sim3d.h"
#include <GL/freeglut.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

/* -------------------------------------------------------------
 * Procedural Texture & Primitives Helpers
 * ------------------------------------------------------------- */

static void ensure_bed_texture(Sim3DState *sim) {
    if (sim->textureInitialized) return;

    const int W = 128;
    const int H = 128;
    unsigned char tex[128 * 128 * 3];

    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            int idx = (y * W + x) * 3;
            int border = (x % 32 < 2 || y % 32 < 2);
            int subGrid = (x % 8 == 0 || y % 8 == 0);

            if (border) {
                tex[idx + 0] = 75;
                tex[idx + 1] = 115;
                tex[idx + 2] = 165;
            } else if (subGrid) {
                tex[idx + 0] = 44;
                tex[idx + 1] = 52;
                tex[idx + 2] = 66;
            } else {
                tex[idx + 0] = 34;
                tex[idx + 1] = 40;
                tex[idx + 2] = 52;
            }
        }
    }

    glGenTextures(1, &sim->bedTextureId);
    glBindTexture(GL_TEXTURE_2D, sim->bedTextureId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, W, H, 0, GL_RGB, GL_UNSIGNED_BYTE, tex);

    sim->textureInitialized = 1;
}

/* Draw an axis-aligned 3D solid box with outward face normals */
static void draw_box(float x0, float y0, float z0, float x1, float y1, float z1) {
    glBegin(GL_QUADS);
        /* Top (+Y) */
        glNormal3f(0.0f, 1.0f, 0.0f);
        glVertex3f(x0, y1, z1);
        glVertex3f(x1, y1, z1);
        glVertex3f(x1, y1, z0);
        glVertex3f(x0, y1, z0);

        /* Bottom (-Y) */
        glNormal3f(0.0f, -1.0f, 0.0f);
        glVertex3f(x0, y0, z0);
        glVertex3f(x1, y0, z0);
        glVertex3f(x1, y0, z1);
        glVertex3f(x0, y0, z1);

        /* Front (+Z) */
        glNormal3f(0.0f, 0.0f, 1.0f);
        glVertex3f(x0, y0, z1);
        glVertex3f(x1, y0, z1);
        glVertex3f(x1, y1, z1);
        glVertex3f(x0, y1, z1);

        /* Back (-Z) */
        glNormal3f(0.0f, 0.0f, -1.0f);
        glVertex3f(x1, y0, z0);
        glVertex3f(x0, y0, z0);
        glVertex3f(x0, y1, z0);
        glVertex3f(x1, y1, z0);

        /* Right (+X) */
        glNormal3f(1.0f, 0.0f, 0.0f);
        glVertex3f(x1, y0, z1);
        glVertex3f(x1, y0, z0);
        glVertex3f(x1, y1, z0);
        glVertex3f(x1, y1, z1);

        /* Left (-X) */
        glNormal3f(-1.0f, 0.0f, 0.0f);
        glVertex3f(x0, y0, z0);
        glVertex3f(x0, y0, z1);
        glVertex3f(x0, y1, z1);
        glVertex3f(x0, y1, z0);
    glEnd();
}

/* Draw a solid capped cylinder along X, Y, or Z axis */
static void draw_cylinder_axis(float cx, float cy, float cz,
                               float radius, float length, int axis) {
    GLUquadric *q = gluNewQuadric();
    gluQuadricNormals(q, GLU_SMOOTH);

    glPushMatrix();
    glTranslatef(cx, cy, cz);
    if (axis == 0) {
        /* Align Z-cylinder along +X */
        glRotatef(90.0f, 0.0f, 1.0f, 0.0f);
    } else if (axis == 1) {
        /* Align Z-cylinder along +Y */
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
    }

    gluCylinder(q, radius, radius, length, 24, 1);

    /* Bottom cap */
    glPushMatrix();
        glRotatef(180.0f, 1.0f, 0.0f, 0.0f);
        gluDisk(q, 0.0f, radius, 24, 1);
    glPopMatrix();

    /* Top cap */
    glPushMatrix();
        glTranslatef(0.0f, 0.0f, length);
        gluDisk(q, 0.0f, radius, 24, 1);
    glPopMatrix();

    glPopMatrix();
    gluDeleteQuadric(q);
}

/* -------------------------------------------------------------
 * Scene Components
 * ------------------------------------------------------------- */

static void draw_floor_grid(void) {
    glDisable(GL_LIGHTING);
    glColor3f(0.16f, 0.21f, 0.29f);
    glLineWidth(1.0f);
    glBegin(GL_LINES);
    for (int i = -6; i <= 6; i++) {
        float p = (float)i * 0.6f;
        glVertex3f(-3.6f, 0.0f, p);
        glVertex3f(3.6f, 0.0f, p);
        glVertex3f(p, 0.0f, -3.6f);
        glVertex3f(p, 0.0f, 3.6f);
    }
    glEnd();
    glEnable(GL_LIGHTING);
}

static void draw_printer_body_and_platform(Sim3DState *sim) {
    /* 1. Four Rubber Vibration-Damping Feet */
    glColor3f(0.12f, 0.13f, 0.16f);
    float fx[2] = { -1.78f, 1.78f };
    float fz[2] = { -1.28f, 1.28f };
    for (int i = 0; i < 2; i++) {
        for (int j = 0; j < 2; j++) {
            draw_cylinder_axis(fx[i], 0.0f, fz[j], 0.14f, 0.12f, 1);
        }
    }

    /* 2. Heavy Industrial Base Chassis */
    glColor3f(0.20f, 0.24f, 0.31f);
    draw_box(-1.95f, 0.12f, -1.45f, 1.95f, 0.48f, 1.45f);

    /* Blue Accent Trim Strip around Base */
    glColor3f(0.18f, 0.46f, 0.85f);
    draw_box(-1.97f, 0.38f, -1.46f, 1.97f, 0.44f, 1.46f);

    /* 3. Stainless Steel Platen / Platform Frame */
    glColor3f(0.45f, 0.50f, 0.58f);
    draw_box(-1.30f, 0.48f, -1.36f, 1.30f, 0.59f, 1.36f);

    /* 4. Procedural Textured Conveyor Bed Surface */
    ensure_bed_texture(sim);
    glEnable(GL_TEXTURE_2D);
    glBindTexture(GL_TEXTURE_2D, sim->bedTextureId);
    glColor3f(1.0f, 1.0f, 1.0f);
    glBegin(GL_QUADS);
        glNormal3f(0.0f, 1.0f, 0.0f);
        glTexCoord2f(0.0f, 0.0f); glVertex3f(-1.22f, 0.60f, -1.28f);
        glTexCoord2f(4.0f, 0.0f); glVertex3f( 1.22f, 0.60f, -1.28f);
        glTexCoord2f(4.0f, 4.0f); glVertex3f( 1.22f, 0.60f,  1.28f);
        glTexCoord2f(0.0f, 4.0f); glVertex3f(-1.22f, 0.60f,  1.28f);
    glEnd();
    glDisable(GL_TEXTURE_2D);

    /* 5. Left & Right Longitudinal Gantry Guide Rails */
    glColor3f(0.72f, 0.76f, 0.82f);
    draw_cylinder_axis(-1.35f, 0.62f, -1.35f, 0.045f, 2.70f, 2);
    draw_cylinder_axis( 1.35f, 0.62f, -1.35f, 0.045f, 2.70f, 2);

    /* Rail End Mounting Blocks */
    glColor3f(0.28f, 0.32f, 0.40f);
    draw_box(-1.42f, 0.48f, -1.42f, -1.28f, 0.70f, -1.28f);
    draw_box(-1.42f, 0.48f,  1.28f, -1.28f, 0.70f,  1.42f);
    draw_box( 1.28f, 0.48f, -1.42f,  1.42f, 0.70f, -1.28f);
    draw_box( 1.28f, 0.48f,  1.28f,  1.42f, 0.70f,  1.42f);

    /* 6. Side Cooling Vent Fins on Chassis */
    glColor3f(0.14f, 0.16f, 0.21f);
    for (int v = 0; v < 5; v++) {
        float vz = -0.80f + v * 0.28f;
        draw_box(-1.98f, 0.18f, vz, -1.94f, 0.34f, vz + 0.14f);
    }

    /* 7. Front-Right Operator Control Console */
    glColor3f(0.16f, 0.19f, 0.25f);
    draw_box(1.36f, 0.48f, 0.96f, 1.92f, 0.68f, 1.40f);
    /* Status LED */
    if (sim->isPlaying) {
        glColor3f(0.20f, 0.95f, 0.42f); /* Green active */
    } else {
        glColor3f(0.95f, 0.68f, 0.15f); /* Amber paused */
    }
    glPushMatrix();
        glTranslatef(1.64f, 0.70f, 1.18f);
        glutSolidSphere(0.055f, 14, 14);
    glPopMatrix();
}

static void draw_printing_rollers(const Sim3DState *sim) {
    float rollerZ[2] = { -1.12f, 1.12f };
    for (int r = 0; r < 2; r++) {
        glPushMatrix();
        glTranslatef(-1.18f, 0.69f, rollerZ[r]);
        glRotatef(sim->rollerAngle, 1.0f, 0.0f, 0.0f);

        /* Main rubberized metallic roller */
        glColor3f(0.32f, 0.36f, 0.44f);
        draw_cylinder_axis(0.0f, 0.0f, 0.0f, 0.095f, 2.36f, 0);

        /* Chrome end shafts */
        glColor3f(0.82f, 0.85f, 0.90f);
        draw_cylinder_axis(-0.14f, 0.0f, 0.0f, 0.04f, 0.14f, 0);
        draw_cylinder_axis(2.36f, 0.0f, 0.0f, 0.04f, 0.14f, 0);

        /* Visual rotation indicator strips along the roller */
        glColor3f(0.92f, 0.65f, 0.18f);
        draw_box(0.15f, 0.088f, -0.02f, 2.21f, 0.102f, 0.02f);
        draw_box(0.15f, -0.102f, -0.02f, 2.21f, -0.088f, 0.02f);

        glPopMatrix();

        /* Roller mounting brackets */
        glColor3f(0.24f, 0.28f, 0.36f);
        draw_box(-1.34f, 0.58f, rollerZ[r] - 0.07f, -1.24f, 0.76f, rollerZ[r] + 0.07f);
        draw_box( 1.24f, 0.58f, rollerZ[r] - 0.07f,  1.34f, 0.76f, rollerZ[r] + 0.07f);
    }
}

static void draw_cmyk_cartridges(const Sim3DState *sim,
                                 RGBColor targetRGB,
                                 const RLInferenceResult *rlRes) {
    /* Dock housing on right side of chassis */
    glColor3f(0.22f, 0.26f, 0.34f);
    draw_box(1.42f, 0.48f, -0.95f, 1.92f, 0.68f, 0.85f);

    float cVal, mVal, yVal, kVal;
    if (sim->useRLMode && rlRes != NULL) {
        cVal = rlRes->optimizedCMYK.c;
        mVal = rlRes->optimizedCMYK.m;
        yVal = rlRes->optimizedCMYK.y;
        kVal = rlRes->optimizedCMYK.k;
    } else {
        rgb_to_cmy(targetRGB, &cVal, &mVal, &yVal);
        kVal = 0.0f;
    }

    float vals[4] = { cVal, mVal, yVal, kVal };
    float colors[4][3] = {
        { 0.10f, 0.80f, 0.95f }, /* Cyan */
        { 0.92f, 0.22f, 0.75f }, /* Magenta */
        { 0.96f, 0.88f, 0.18f }, /* Yellow */
        { 0.12f, 0.13f, 0.16f }  /* Key / Black */
    };

    float zPositions[4] = { -0.68f, -0.26f, 0.16f, 0.58f };

    for (int i = 0; i < 4; i++) {
        float cx = 1.67f;
        float cz = zPositions[i];
        float baseY = 0.68f;
        float maxH = 0.92f;

        /* Remaining level inside cartridge = inversely proportional to ink consumed */
        float drawFraction = vals[i] * 0.60f * sim->printProgress;
        float levelH = maxH * (0.95f - drawFraction);
        if (levelH < 0.12f) levelH = 0.12f;

        /* Cartridge Metallic Dock Collar */
        glColor3f(0.38f, 0.42f, 0.48f);
        draw_box(cx - 0.16f, baseY, cz - 0.15f, cx + 0.16f, baseY + 0.08f, cz + 0.15f);

        /* Inner Dynamic Ink Volume Column */
        glColor3f(colors[i][0], colors[i][1], colors[i][2]);
        draw_box(cx - 0.11f, baseY + 0.08f, cz - 0.10f,
                 cx + 0.11f, baseY + 0.08f + levelH, cz + 0.10f);

        /* Outer Structural Frame Struts (so inner ink level is clearly visible) */
        glColor3f(0.60f, 0.65f, 0.72f);
        draw_box(cx - 0.14f, baseY + 0.08f, cz - 0.13f, cx - 0.11f, baseY + 0.08f + maxH, cz - 0.10f);
        draw_box(cx + 0.11f, baseY + 0.08f, cz - 0.13f, cx + 0.14f, baseY + 0.08f + maxH, cz - 0.10f);
        draw_box(cx - 0.14f, baseY + 0.08f, cz + 0.10f, cx - 0.11f, baseY + 0.08f + maxH, cz + 0.13f);
        draw_box(cx + 0.11f, baseY + 0.08f, cz + 0.10f, cx + 0.14f, baseY + 0.08f + maxH, cz + 0.13f);

        /* Cartridge Top Cap */
        glColor3f(0.28f, 0.32f, 0.40f);
        draw_box(cx - 0.15f, baseY + 0.08f + maxH, cz - 0.14f,
                 cx + 0.15f, baseY + 0.16f + maxH, cz + 0.14f);

        /* Color Identification Cap Badge */
        glColor3f(colors[i][0], colors[i][1], colors[i][2]);
        draw_box(cx - 0.09f, baseY + 0.16f + maxH, cz - 0.08f,
                 cx + 0.09f, baseY + 0.20f + maxH, cz + 0.08f);
    }
}

static void draw_3d_tag_with_thickness(const Sim3DState *sim,
                                       RGBColor targetRGB,
                                       const RLInferenceResult *rlRes) {
    /* Tag physical geometry dimensions */
    float x0 = -0.58f, x1 = 0.58f;
    float z0 = -0.82f, z1 = 0.82f;
    float yBot = 0.605f;
    float yTop = 0.685f; /* 0.08 unit 3D tag thickness */

    /* Effective tag color (from RL simulated RGB or baseline target RGB) */
    RGBColor printedColor = (sim->useRLMode && rlRes != NULL) ? rlRes->simulatedRGB : targetRGB;
    float activeZ = z0 + sim->printProgress * (z1 - z0);

    /* Side walls and bottom of extruded 3D tag (white cardstock core) */
    glColor3f(0.86f, 0.88f, 0.91f);
    glBegin(GL_QUADS);
        /* Bottom */
        glNormal3f(0.0f, -1.0f, 0.0f);
        glVertex3f(x0, yBot, z0); glVertex3f(x1, yBot, z0);
        glVertex3f(x1, yBot, z1); glVertex3f(x0, yBot, z1);
        /* Front (+Z) */
        glNormal3f(0.0f, 0.0f, 1.0f);
        glVertex3f(x0, yBot, z1); glVertex3f(x1, yBot, z1);
        glVertex3f(x1, yTop, z1); glVertex3f(x0, yTop, z1);
        /* Back (-Z) */
        glNormal3f(0.0f, 0.0f, -1.0f);
        glVertex3f(x1, yBot, z0); glVertex3f(x0, yBot, z0);
        glVertex3f(x0, yTop, z0); glVertex3f(x1, yTop, z0);
        /* Right (+X) */
        glNormal3f(1.0f, 0.0f, 0.0f);
        glVertex3f(x1, yBot, z1); glVertex3f(x1, yBot, z0);
        glVertex3f(x1, yTop, z0); glVertex3f(x1, yTop, z1);
        /* Left (-X) */
        glNormal3f(-1.0f, 0.0f, 0.0f);
        glVertex3f(x0, yBot, z0); glVertex3f(x0, yBot, z1);
        glVertex3f(x0, yTop, z1); glVertex3f(x0, yTop, z0);
    glEnd();

    /* Top face split at activeZ: Printed region [z0..activeZ] + Blank cardstock [activeZ..z1] */
    if (activeZ > z0 + 0.002f) {
        glColor3f(printedColor.r, printedColor.g, printedColor.b);
        glBegin(GL_QUADS);
            glNormal3f(0.0f, 1.0f, 0.0f);
            glVertex3f(x0, yTop, activeZ);
            glVertex3f(x1, yTop, activeZ);
            glVertex3f(x1, yTop, z0);
            glVertex3f(x0, yTop, z0);
        glEnd();
    }

    if (activeZ < z1 - 0.002f) {
        glColor3f(0.95f, 0.95f, 0.97f);
        glBegin(GL_QUADS);
            glNormal3f(0.0f, 1.0f, 0.0f);
            glVertex3f(x0, yTop, z1);
            glVertex3f(x1, yTop, z1);
            glVertex3f(x1, yTop, activeZ);
            glVertex3f(x0, yTop, activeZ);
        glEnd();
    }

    /* Raised 3D Discount Ribbon Strip (appears once print head passes z = -0.25) */
    if (activeZ > -0.25f) {
        float ribEnd = (activeZ < -0.02f) ? activeZ : -0.02f;
        glColor3f(0.92f, 0.18f, 0.24f);
        draw_box(-0.42f, yTop, -0.40f, 0.42f, yTop + 0.012f, ribEnd);
    }

    /* Simulated QR / Barcode Print Block (appears once print head passes z = +0.20) */
    if (activeZ > 0.20f) {
        float qrEnd = (activeZ < 0.62f) ? activeZ : 0.62f;
        glColor3f(0.97f, 0.97f, 0.98f);
        draw_box(-0.22f, yTop, 0.20f, 0.22f, yTop + 0.008f, qrEnd);

        /* Inner QR pattern bars */
        glColor3f(0.10f, 0.12f, 0.16f);
        if (qrEnd > 0.34f) draw_box(-0.18f, yTop + 0.008f, 0.24f, -0.06f, yTop + 0.012f, 0.34f);
        if (qrEnd > 0.34f) draw_box( 0.06f, yTop + 0.008f, 0.24f,  0.18f, yTop + 0.012f, 0.34f);
        if (qrEnd > 0.56f) draw_box(-0.18f, yTop + 0.008f, 0.46f, -0.06f, yTop + 0.012f, 0.56f);
        if (qrEnd > 0.56f) draw_box(-0.02f, yTop + 0.008f, 0.38f,  0.14f, yTop + 0.012f, 0.56f);
    }

    /* 3D Hanging Eyelet Ring at Top End of Tag */
    glColor3f(0.84f, 0.86f, 0.90f);
    glPushMatrix();
        glTranslatef(0.0f, yTop + 0.005f, -0.66f);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        GLUquadric *q = gluNewQuadric();
        gluQuadricNormals(q, GLU_SMOOTH);
        gluDisk(q, 0.055f, 0.095f, 24, 1);
        gluDeleteQuadric(q);
    glPopMatrix();

    glColor3f(0.16f, 0.20f, 0.28f);
    glPushMatrix();
        glTranslatef(0.0f, yTop + 0.006f, -0.66f);
        glRotatef(-90.0f, 1.0f, 0.0f, 0.0f);
        GLUquadric *q2 = gluNewQuadric();
        gluDisk(q2, 0.0f, 0.055f, 24, 1);
        gluDeleteQuadric(q2);
    glPopMatrix();
}

static void draw_moving_gantry_and_head(const Sim3DState *sim,
                                        RGBColor targetRGB,
                                        const RLInferenceResult *rlRes) {
    float activeZ = -0.82f + sim->printProgress * 1.64f;
    float headX = 0.54f * sinf(sim->headPhase);

    /* 1. Sliding Gantry Uprights & Bridge (moves along Z with activeZ) */
    glColor3f(0.28f, 0.33f, 0.42f);
    /* Left gantry column */
    draw_box(-1.42f, 0.62f, activeZ - 0.09f, -1.24f, 1.56f, activeZ + 0.09f);
    /* Right gantry column */
    draw_box( 1.24f, 0.62f, activeZ - 0.09f,  1.42f, 1.56f, activeZ + 0.09f);

    /* Top structural bridge beam */
    glColor3f(0.22f, 0.27f, 0.36f);
    draw_box(-1.44f, 1.42f, activeZ - 0.09f, 1.44f, 1.58f, activeZ + 0.09f);

    /* Dual Chrome X-Axis Linear Guide Rods */
    glColor3f(0.82f, 0.85f, 0.90f);
    draw_cylinder_axis(-1.26f, 1.22f, activeZ, 0.03f, 2.52f, 0);
    draw_cylinder_axis(-1.26f, 1.34f, activeZ, 0.03f, 2.52f, 0);

    /* Stepper Motor Housing mounted on Left Gantry Pillar */
    glColor3f(0.15f, 0.17f, 0.22f);
    draw_box(-1.60f, 1.18f, activeZ - 0.11f, -1.42f, 1.42f, activeZ + 0.11f);
    glColor3f(0.80f, 0.84f, 0.88f);
    draw_cylinder_axis(-1.66f, 1.30f, activeZ, 0.06f, 0.08f, 0);

    /* 2. Moving Print Head Carriage (slides along X-axis rails) */
    glColor3f(0.16f, 0.42f, 0.78f);
    draw_box(headX - 0.18f, 1.06f, activeZ - 0.13f, headX + 0.18f, 1.40f, activeZ + 0.13f);

    /* Vertical Z-Stage Nozzle Assembly */
    glColor3f(0.32f, 0.36f, 0.44f);
    draw_box(headX - 0.13f, 0.90f, activeZ - 0.09f, headX + 0.13f, 1.08f, activeZ + 0.09f);

    /* 4 Micro-Nozzle Tips (C, M, Y, K) underneath head */
    float nOffsets[4] = { -0.075f, -0.025f, 0.025f, 0.075f };
    float nColors[4][3] = {
        { 0.10f, 0.80f, 0.95f },
        { 0.92f, 0.22f, 0.75f },
        { 0.96f, 0.88f, 0.18f },
        { 0.15f, 0.16f, 0.20f }
    };
    for (int i = 0; i < 4; i++) {
        glColor3f(nColors[i][0], nColors[i][1], nColors[i][2]);
        draw_cylinder_axis(headX + nOffsets[i], 0.85f, activeZ, 0.016f, 0.055f, 1);
    }

    /* 3. Ink Deposition Spray Visualization when Printing */
    if (sim->isPlaying && sim->printProgress < 0.99f && fabsf(headX) <= 0.58f) {
        RGBColor sprayCol = (sim->useRLMode && rlRes != NULL) ? rlRes->simulatedRGB : targetRGB;
        glDisable(GL_LIGHTING);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        /* Translucent ink spray cone */
        glColor4f(sprayCol.r, sprayCol.g, sprayCol.b, 0.45f);
        glBegin(GL_TRIANGLES);
            glVertex3f(headX, 0.85f, activeZ);
            glVertex3f(headX - 0.05f, 0.69f, activeZ - 0.04f);
            glVertex3f(headX + 0.05f, 0.69f, activeZ - 0.04f);

            glVertex3f(headX, 0.85f, activeZ);
            glVertex3f(headX + 0.05f, 0.69f, activeZ + 0.04f);
            glVertex3f(headX - 0.05f, 0.69f, activeZ + 0.04f);
        glEnd();

        /* Animated ink droplets */
        glPointSize(4.0f);
        glColor4f(0.30f, 0.92f, 1.00f, 0.85f);
        glBegin(GL_POINTS);
        for (int d = 0; d < 4; d++) {
            float dropT = fmodf(sim->animTime * 4.5f + d * 0.25f, 1.0f);
            float dy = 0.85f - dropT * 0.16f;
            float dx = headX + nOffsets[d] * (1.0f - dropT * 0.3f);
            glVertex3f(dx, dy, activeZ);
        }
        glEnd();
        glPointSize(1.0f);

        glDisable(GL_BLEND);
        glEnable(GL_LIGHTING);
    }
}

/* -------------------------------------------------------------
 * Public API
 * ------------------------------------------------------------- */

void sim3d_init(Sim3DState *sim) {
    memset(sim, 0, sizeof(*sim));
    sim->camYaw = 38.0f;
    sim->camPitch = 28.0f;
    sim->camDist = 5.4f;
    sim->camTargetY = 0.85f;
    sim->isPlaying = 0;
    sim->useRLMode = 1;
    sim->printSpeed = 1.0f;
    sim->printProgress = 0.0f;
    sim->headPhase = 0.4f;
    sim->rollerAngle = 0.0f;
}

void sim3d_update(Sim3DState *sim, float dt) {
    if (!sim->isPlaying) return;
    if (dt <= 0.0f || dt > 0.1f) dt = 0.016f;

    float speed = sim->printSpeed;
    if (speed < 0.25f) speed = 0.25f;
    if (speed > 2.0f) speed = 2.0f;
    float scaledDt = dt * speed;
    sim->animTime += scaledDt;
    sim->headPhase += scaledDt * 4.2f;
    sim->rollerAngle = fmodf(sim->rollerAngle + scaledDt * 55.0f, 360.0f);

    sim->printProgress += scaledDt * 0.10f;
    if (sim->printProgress >= 1.0f) {
        sim->printProgress = 1.0f;
        sim->isPlaying = 0;
    }
}

void sim3d_set_preset_view(Sim3DState *sim, int presetId) {
    switch (presetId) {
        case 0: /* Isometric */
            sim->camYaw = 38.0f;
            sim->camPitch = 28.0f;
            sim->camDist = 5.4f;
            break;
        case 1: /* Front */
            sim->camYaw = 0.0f;
            sim->camPitch = 18.0f;
            sim->camDist = 5.2f;
            break;
        case 2: /* Top */
            sim->camYaw = 0.0f;
            sim->camPitch = 78.0f;
            sim->camDist = 5.6f;
            break;
        case 3: /* Side (Cartridges) */
            sim->camYaw = 84.0f;
            sim->camPitch = 22.0f;
            sim->camDist = 5.4f;
            break;
        default:
            break;
    }
}

void sim3d_zoom(Sim3DState *sim, float delta) {
    sim->camDist += delta;
    if (sim->camDist < 3.0f) sim->camDist = 3.0f;
    if (sim->camDist > 11.0f) sim->camDist = 11.0f;
}

void sim3d_start_print(Sim3DState *sim) {
    if (sim->printProgress >= 1.0f) {
        sim->printProgress = 0.0f;
    }
    sim->isPlaying = 1;
}

void sim3d_pause_print(Sim3DState *sim) {
    sim->isPlaying = 0;
}

void sim3d_reset_print(Sim3DState *sim) {
    sim->printProgress = 0.0f;
    sim->headPhase = 0.0f;
    sim->rollerAngle = 0.0f;
    sim->animTime = 0.0f;
    sim->isPlaying = 0;
}

void sim3d_restart_print(Sim3DState *sim) {
    sim3d_reset_print(sim);
    sim3d_start_print(sim);
}

void sim3d_render(Sim3DState *sim,
                  RGBColor targetRGB,
                  const MLPredictionResult *mlPred,
                  const RLInferenceResult *rlRes,
                  int viewportX,
                  int viewportY,
                  int viewportHeight,
                  float scale) {
    (void)mlPred;

    int vpX = viewportX + (int)lroundf((float)SIM3D_VIEW_X * scale);
    int vpY = viewportY + viewportHeight -
              (int)lroundf((float)(SIM3D_VIEW_Y + SIM3D_VIEW_H) * scale);
    int vpW = (int)lroundf((float)SIM3D_VIEW_W * scale);
    int vpH = (int)lroundf((float)SIM3D_VIEW_H * scale);

    glViewport(vpX, vpY, vpW, vpH);
    glScissor(vpX, vpY, vpW, vpH);
    glEnable(GL_SCISSOR_TEST);

    /* Clear 3D viewport background & depth buffer */
    glClearColor(0.08f, 0.10f, 0.15f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    /* Configure Perspective Camera */
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(42.0, (double)vpW / (double)vpH, 0.1, 100.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    float yawRad = sim->camYaw * (float)(M_PI / 180.0);
    float pitchRad = sim->camPitch * (float)(M_PI / 180.0);
    float camX = sim->camDist * cosf(pitchRad) * sinf(yawRad);
    float camY = sim->camTargetY + sim->camDist * sinf(pitchRad);
    float camZ = sim->camDist * cosf(pitchRad) * cosf(yawRad);

    gluLookAt(camX, camY, camZ,
              0.10, sim->camTargetY, 0.0,
              0.0, 1.0, 0.0);

    /* Enable Depth Testing & Smooth Lighting */
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_NORMALIZE);
    glShadeModel(GL_SMOOTH);
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHT1);
    glEnable(GL_COLOR_MATERIAL);
    glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);

    GLfloat globalAmb[] = { 0.28f, 0.30f, 0.35f, 1.0f };
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, globalAmb);

    GLfloat light0Pos[] = { 4.0f, 6.5f, 4.5f, 1.0f };
    GLfloat light0Diff[] = { 0.92f, 0.94f, 0.98f, 1.0f };
    GLfloat light0Spec[] = { 0.65f, 0.65f, 0.70f, 1.0f };
    glLightfv(GL_LIGHT0, GL_POSITION, light0Pos);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light0Diff);
    glLightfv(GL_LIGHT0, GL_SPECULAR, light0Spec);

    GLfloat light1Pos[] = { -4.0f, 3.0f, -3.5f, 1.0f };
    GLfloat light1Diff[] = { 0.35f, 0.45f, 0.65f, 1.0f };
    glLightfv(GL_LIGHT1, GL_POSITION, light1Pos);
    glLightfv(GL_LIGHT1, GL_DIFFUSE, light1Diff);

    GLfloat matSpec[] = { 0.35f, 0.35f, 0.40f, 1.0f };
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, matSpec);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 36.0f);

    /* Render 3D Scene Geometry */
    draw_floor_grid();
    draw_printer_body_and_platform(sim);
    draw_printing_rollers(sim);
    draw_cmyk_cartridges(sim, targetRGB, rlRes);
    draw_3d_tag_with_thickness(sim, targetRGB, rlRes);
    draw_moving_gantry_and_head(sim, targetRGB, rlRes);

    /* Restore clean 2D state for dashboard HUD rendering */
    glDisable(GL_LIGHT0);
    glDisable(GL_LIGHT1);
    glDisable(GL_LIGHTING);
    glDisable(GL_COLOR_MATERIAL);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_SCISSOR_TEST);
}
