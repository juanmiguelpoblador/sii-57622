#include "glut.h"
#include "MundoServidor.h"

// Objeto global
MundoServidor mundo;

// Callbacks
void OnDraw(void);
void OnTimer(int value);

int main(int argc, char* argv[])
{
    glutInit(&argc, argv);
    glutInitWindowSize(800, 600);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutCreateWindow("Servidor");

    glutDisplayFunc(OnDraw);

    glutTimerFunc(25, OnTimer, 0);
   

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

