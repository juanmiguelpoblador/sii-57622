#include "glut.h"
#include "MundoCliente.h"

// Objeto global
MundoCliente mundo;

// Callbacks
void OnDraw(void);
void OnTimer(int value);
void OnKeyboardDown(unsigned char key, int x, int y);
void OnKeyboardUp(unsigned char key, int x, int y);

int main(int argc, char* argv[])
{
    glutInit(&argc, argv);
    glutInitWindowSize(800, 600);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutCreateWindow("Cliente");

    glutDisplayFunc(OnDraw);

    glutTimerFunc(25, OnTimer, 0);

    glutKeyboardFunc(OnKeyboardDown);
    glutKeyboardUpFunc(OnKeyboardUp);

    glutSetCursor(GLUT_CURSOR_FULL_CROSSHAIR);

    mundo.InitGL();

    glutMainLoop();

    return 0;
}

void OnDraw(void)
{
    mundo.OnDraw();
}

void OnTimer(int value)
{
    mundo.OnTimer(value);

    glutTimerFunc(25, OnTimer, 0);
    glutPostRedisplay();
}

void OnKeyboardDown(unsigned char key, int x, int y)
{
    mundo.OnKeyboardDown(key, x, y);
    glutPostRedisplay();
}

void OnKeyboardUp(unsigned char key, int x, int y)
{
    mundo.OnKeyboardUp(key, x, y);
    glutPostRedisplay();
}
