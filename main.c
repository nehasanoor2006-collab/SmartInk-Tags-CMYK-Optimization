/**
 * SmartInk Tags - CMY/CMYK Ink Optimization
 * File: main.c
 * Description: Program entry point, window creation, and FreeGLUT event loop.
 */

#include <GL/freeglut.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dashboard.h"

static void reshape(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, WINDOW_WIDTH, WINDOW_HEIGHT, 0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

int main(int argc, char **argv) {
    printf("========================================================\n");
    printf(" SmartInk Tags - CMY/CMYK Ink Optimization\n");
    printf(" Complete 10-Screen College Project Demonstration Suite\n");
    printf(" Developed in Pure C with OpenGL & FreeGLUT\n");
    printf("========================================================\n");
    printf("Navigation Controls:\n");
    printf(" [1] Screen 1: Main Menu Landing Screen\n");
    printf(" [2] Screen 2: Tag Description & Concept\n");
    printf(" [3] Screen 3: Discount Tag Selection (25%%, 50%%, 75%%)\n");
    printf(" [4] Screen 4: RGB Colour Customization Studio\n");
    printf(" [5] Screen 5: Colour Conversion Results (RGB -> CMY/CMYK)\n");
    printf(" [6] Screen 6: Four Ink Optimization Methods Breakdown\n");
    printf(" [7] Screen 7: Graphical Ink Comparison Bar Chart\n");
    printf(" [8] Screen 8: Smart Tag QR Code Generation\n");
    printf(" [9] Screen 9: Cost & Production Efficiency Analysis\n");
    printf(" [0] Screen 10: Complete Multi-Panel Dashboard Output\n");
    printf("--------------------------------------------------------\n");
    printf(" Shortcuts: [M] Menu | [N] Next Screen | [P] Prev Screen\n");
    printf("            [C] Auto-Capture All 10 Report Screenshots\n");
    printf("            [R] Reset to Default | [Q/ESC] Exit\n");
    printf(" Mouse: Click any top navigation tab, buttons, or sliders.\n");
    printf("========================================================\n");

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    glutInitWindowPosition(60, 40);
    glutCreateWindow("SmartInk Tags - CMY/CMYK Ink Optimization (OpenGL & FreeGLUT)");

    init_dashboard();

    glutDisplayFunc(render_dashboard);
    glutReshapeFunc(reshape);
    glutMouseFunc(handle_mouse_click);
    glutMotionFunc(handle_mouse_motion);
    glutKeyboardFunc(handle_keyboard);

    if (argc > 1 && strcmp(argv[1], "--capture") == 0) {
        capture_all_screenshots();
        return 0;
    }

    glutMainLoop();
    return 0;
}
