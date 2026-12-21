/**
 * SmartInk Tags - CMY/CMYK Ink Optimization
 * File: main.c
 * Description: Program entry point, window creation (with Depth Buffer for 3D),
 *              and FreeGLUT event/animation loop.
 */

#include <GL/freeglut.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "dashboard.h"

static void reshape(int w, int h) {
    if (h <= 0) h = 1;
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, WINDOW_WIDTH, WINDOW_HEIGHT, 0);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

static void timer_tick(int value) {
    (void)value;
    update_dashboard_animation(0.016f);
    glutTimerFunc(16, timer_tick, 0);
}

int main(int argc, char **argv) {
    printf("========================================================\n");
    printf(" SmartInk Tags - CMY/CMYK Ink Optimization\n");
    printf(" Integrated ML (KNN) + 3D Printer Sim + RL (Q-Learning)\n");
    printf(" Developed in Pure C with OpenGL & FreeGLUT\n");
    printf("========================================================\n");
    printf("Navigation Controls:\n");
    printf(" [1]  Screen 1:  Main Menu Landing Screen\n");
    printf(" [2]  Screen 2:  Tag Description & Concept\n");
    printf(" [3]  Screen 3:  Discount Tag Selection (25%%, 50%%, 75%%)\n");
    printf(" [4]  Screen 4:  RGB Colour Customization Studio\n");
    printf(" [5]  Screen 5:  Colour Conversion Results (RGB -> CMY/CMYK)\n");
    printf(" [6]  Screen 6:  Four Ink Optimization Methods Breakdown\n");
    printf(" [7]  Screen 7:  Graphical Ink Comparison Bar Chart\n");
    printf(" [8]  Screen 8:  Smart Tag QR Code Generation\n");
    printf(" [9]  Screen 9:  Cost & Production Efficiency Analysis\n");
    printf(" [0]  Screen 10: Complete Multi-Panel Dashboard Output\n");
    printf(" [F1] Screen 11: ML Colour Classification (KNN + Conf Matrix)\n");
    printf(" [F2] Screen 12: Interactive 3D OpenGL Printer Simulation\n");
    printf(" [F3] Screen 13: RL Q-Learning Optimization & Training Curves\n");
    printf(" [F4] Screen 14: Integrated ML + RL Before/After Comparison\n");
    printf("--------------------------------------------------------\n");
    printf(" Shortcuts: [M] Menu | [N/P] Next/Prev | [C] Capture All\n");
    printf("            [T] Retrain RL | [Space] Play/Pause 3D | [R] Reset\n");
    printf("            [Q/ESC] Exit | 3D: Drag to Rotate, Wheel to Zoom\n");
    printf("========================================================\n");

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    glutInitWindowPosition(60, 40);
    glutCreateWindow("SmartInk Tags - ML, 3D Simulation & RL Optimization (OpenGL)");

    init_dashboard();

    glutDisplayFunc(render_dashboard);
    glutReshapeFunc(reshape);
    glutMouseFunc(handle_mouse_click);
    glutMotionFunc(handle_mouse_motion);
    glutMouseWheelFunc(handle_mouse_wheel);
    glutKeyboardFunc(handle_keyboard);
    glutSpecialFunc(handle_special_key);

    if (argc > 1 && strcmp(argv[1], "--capture") == 0) {
        capture_all_screenshots();
        return 0;
    }

    glutTimerFunc(16, timer_tick, 0);
    glutMainLoop();
    return 0;
}
