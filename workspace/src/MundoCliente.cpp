#include <fstream>
#include "MundoCliente.h"
#include "glut.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>

//////////////////////////////////////////////////////////////////////
// Construction / Destruction
//////////////////////////////////////////////////////////////////////

MundoCliente::MundoCliente()
{
    fd_coordenadas = -1;
    fd_comandos = -1;

    Init();
}

MundoCliente::~MundoCliente()
{
    if(fd_coordenadas != -1)
        close(fd_coordenadas);

    if(fd_comandos != -1)
        close(fd_comandos);

    unlink("fifo_comandos");
}

//////////////////////////////////////////////////////////////////////
// Inicialización del mundo
//////////////////////////////////////////////////////////////////////

void MundoCliente::Init()
{
    Plano p;

    // Pared inferior
    p.x1=-7; p.y1=-5;
    p.x2=7;  p.y2=-5;
    paredes.push_back(p);

    // Pared superior
    p.x1=-7; p.y1=5;
    p.x2=7;  p.y2=5;
    paredes.push_back(p);

    // Fondo izquierdo
    fondo_izq.r=0;
    fondo_izq.x1=-7; fondo_izq.y1=-5;
    fondo_izq.x2=-7; fondo_izq.y2=5;

    // Fondo derecho
    fondo_dcho.r=0;
    fondo_dcho.x1=7; fondo_dcho.y1=-5;
    fondo_dcho.x2=7; fondo_dcho.y2=5;

    // Jugador 1
    jugador1.g=0;
    jugador1.x1=-6; jugador1.y1=-1;
    jugador1.x2=-6; jugador1.y2=1;

    // Jugador 2
    jugador2.g=0;
    jugador2.x1=6; jugador2.y1=-1;
    jugador2.x2=6; jugador2.y2=1;

    puntos1=0;
    puntos2=0;

    // Abrir FIFO para recibir coordenadas del servidor
    fd_coordenadas = open("fifo_coordenadas", O_RDONLY);

    if(fd_coordenadas < 0)
    {
        perror("Error abriendo FIFO de coordenadas");
        exit(1);
    }

    // Crear FIFO para enviar comandos al servidor
    if(mkfifo("fifo_comandos", 0666) == -1)
    {
        if(errno != EEXIST)
        {
            perror("Error creando FIFO de comandos");
            exit(1);
        }
    }

    // Abrir FIFO para enviar comandos
    fd_comandos = open("fifo_comandos", O_WRONLY);

    if(fd_comandos < 0)
    {
        perror("Error abriendo FIFO de comandos");
        exit(1);
    }

    // Evitar que la recepción de coordenadas bloquee la interfaz
int flags = fcntl(fd_coordenadas, F_GETFL, 0);

if(flags == -1 || fcntl(fd_coordenadas, F_SETFL, flags | O_NONBLOCK) == -1)
{
    perror("Error configurando FIFO de coordenadas");
    exit(1);
}
}

//////////////////////////////////////////////////////////////////////
// Inicialización gráfica
//////////////////////////////////////////////////////////////////////

void MundoCliente::InitGL()
{
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHTING);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_COLOR_MATERIAL);

    glMatrixMode(GL_PROJECTION);
    gluPerspective(40.0, 800/600.0f, 0.1, 150);
}

//////////////////////////////////////////////////////////////////////
// Dibujar texto
//////////////////////////////////////////////////////////////////////

void print(char *mensaje, int x, int y, float r, float g, float b)
{
    glDisable(GL_LIGHTING);

    glMatrixMode(GL_TEXTURE);
    glPushMatrix();
    glLoadIdentity();

    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();

    gluOrtho2D(0, glutGet(GLUT_WINDOW_WIDTH),
               0, glutGet(GLUT_WINDOW_HEIGHT));

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
    glColor3f(r,g,b);

    glRasterPos3f(x, glutGet(GLUT_WINDOW_HEIGHT)-18-y, 0);

    int len = strlen(mensaje);

    for(int i=0; i<len; i++)
        glutBitmapCharacter(GLUT_BITMAP_HELVETICA_18, mensaje[i]);

    glMatrixMode(GL_TEXTURE);
    glPopMatrix();

    glMatrixMode(GL_PROJECTION);
    glPopMatrix();

    glMatrixMode(GL_MODELVIEW);
    glPopMatrix();

    glEnable(GL_DEPTH_TEST);
}

//////////////////////////////////////////////////////////////////////
// Dibujar mundo
//////////////////////////////////////////////////////////////////////

void MundoCliente::OnDraw()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    gluLookAt(0.0, 0, 17,
              0.0, 0.0, 0.0,
              0.0, 1.0, 0.0);

    char cad[100];

    sprintf(cad,"Jugador1: %d",puntos1);
    print(cad,10,0,1,1,1);

    sprintf(cad,"Jugador2: %d",puntos2);
    print(cad,650,0,1,1,1);

    int i;

    for(i=0; i<paredes.size(); i++)
        paredes[i].Dibuja();

    fondo_izq.Dibuja();
    fondo_dcho.Dibuja();

    jugador1.Dibuja();
    jugador2.Dibuja();
    esfera.Dibuja();

    glutSwapBuffers();
}

//////////////////////////////////////////////////////////////////////
// Actualización: recibir coordenadas del servidor
//////////////////////////////////////////////////////////////////////

void MundoCliente::OnTimer(int value)
{
    // El servidor envía cada mensaje terminado en '\0'.
    // Guardamos los datos recibidos hasta completar un mensaje.

    static char mensaje[512];
    static int posicion = 0;

    char datos_recibidos[512];

    int n = read(fd_coordenadas,
                 datos_recibidos,
                 sizeof(datos_recibidos));

    if(n > 0)
    {
        for(int i=0; i<n; i++)
        {
            if(datos_recibidos[i] == '\0')
            {
                mensaje[posicion] = '\0';

int valores = sscanf(mensaje,
                     "%f %f %f %f %f %f %f %f %f %f %d %d",
                     &esfera.centro.x,
                     &esfera.centro.y,
                     &jugador1.x1,
                     &jugador1.y1,
                     &jugador1.x2,
                     &jugador1.y2,
                     &jugador2.x1,
                     &jugador2.y1,
                     &jugador2.x2,
                     &jugador2.y2,
                     &puntos1,
                     &puntos2);

if(valores != 12)
{
    printf("Error: mensaje de coordenadas incompleto\n");
}
                posicion = 0;
            }
            else
            {
                if(posicion < sizeof(mensaje)-1)
                {
                    mensaje[posicion] = datos_recibidos[i];
                    posicion++;
                }
                else
                {
                    // Evitar desbordamientos si llega un mensaje incorrecto
                    posicion = 0;
                }
            }
        }
    }
}

//////////////////////////////////////////////////////////////////////
// Teclado: enviar comandos al servidor
//////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////
// Teclado: enviar comandos al servidor
//////////////////////////////////////////////////////////////////////

void MundoCliente::OnKeyboardDown(unsigned char key, int x, int y)
{
    if(key == 'l' || key == 'o')
    {
        write(fd_comandos, &key, 1);
    }
}
void MundoCliente::OnKeyboardUp(unsigned char key, int x, int y)
{
    char comando;

    if(key == 'l')
        comando = 'L';
    else if(key == 'o')
        comando = 'O';
    else
        return;

    write(fd_comandos, &comando, 1);
}
