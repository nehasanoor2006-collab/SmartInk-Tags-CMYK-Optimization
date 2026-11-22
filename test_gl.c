#include <GL/freeglut.h>
#include <stdio.h>

void display(void) {
    glClearColor(0.12f, 0.45f, 0.85f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glFlush();
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_SINGLE | GLUT_RGB);
    glutInitWindowSize(400, 300);
    glutInitWindowPosition(100, 100);
    glutCreateWindow("OpenGL & FreeGLUT Verification Window");
    glutDisplayFunc(display);
    printf("SUCCESS: OpenGL and FreeGLUT initialized correctly!\n");
    return 0;
}
