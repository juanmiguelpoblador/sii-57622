#include <fstream>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <errno.h>

#include "MundoServidor.h"
#include "glut.h"

//////////////////////////////////////////////////////////////////////
// Hilo de recepción de comandos
//////////////////////////////////////////////////////////////////////

void* hilo_comandos(void* d)
{
    MundoServidor* p = (MundoServidor*)d;

    p->RecibeComandosJugador();

    return NULL;
}

//////////////////////////////////////////////////////////////////////
// Construction / Destruction
//////////////////////////////////////////////////////////////////////

MundoServidor::MundoServidor()
{
    Init();
}

MundoServidor::~MundoServidor()
{
    close(fd_fifo);
    close(fd_coordenadas);

    if(fd_comandos != -1)
        close(fd_comandos);

    munmap(datos, sizeof(DatosMemCompartida));

    unlink("fifo_coordenadas");
pthread_mutex_destroy(&mutex_comandos);
}

//////////////////////////////////////////////////////////////////////
// Inicialización gráfica
//////////////////////////////////////////////////////////////////////

void MundoServidor::InitGL()
{
    glEnable(GL_LIGHT0);
    glEnable(GL_LIGHTING);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_COLOR_MATERIAL);

    glMatrixMode(GL_PROJECTION);
    gluPerspective(40.0, 800/600.0f, 0.1, 150);
}

//////////////////////////////////////////////////////////////////////
// Inicialización del mundo
//////////////////////////////////////////////////////////////////////

void MundoServidor::Init()
{
    fd_comandos = -1;
pthread_mutex_init(&mutex_comandos, NULL);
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

    // Inicializar memoria compartida
    int fd_mem = open("memoria", O_RDWR | O_CREAT, 0666);

    if (fd_mem < 0)
    {
        perror("Error al abrir memoria");
        exit(1);
    }

    ftruncate(fd_mem, sizeof(DatosMemCompartida));

    datos = (DatosMemCompartida*) mmap(
        NULL,
        sizeof(DatosMemCompartida),
        PROT_READ | PROT_WRITE,
        MAP_SHARED,
        fd_mem,
        0
    );

    if (datos == MAP_FAILED)
    {
        perror("Error en mmap");
        close(fd_mem);
        exit(1);
    }

    close(fd_mem);

    datos->accion = 0;

    // Abrir FIFO del logger
    fd_fifo = open("fifo", O_WRONLY);

    if (fd_fifo < 0)
    {
        perror("Error al abrir FIFO del logger");
        exit(1);
    }

    // Crear FIFO para enviar coordenadas al cliente
    if (mkfifo("fifo_coordenadas", 0666) == -1)
    {
        if (errno != EEXIST)
        {
            perror("Error creando FIFO de coordenadas");
            exit(1);
        }
    }

    // Abrir FIFO de coordenadas para escritura
    fd_coordenadas = open("fifo_coordenadas", O_WRONLY);

    if (fd_coordenadas < 0)
    {
        perror("Error abriendo FIFO de coordenadas");
        exit(1);
    }

    // Crear hilo para recibir las teclas del cliente
    pthread_create(&thid1, NULL, hilo_comandos, this);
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

    gluOrtho2D(
        0, glutGet(GLUT_WINDOW_WIDTH),
        0, glutGet(GLUT_WINDOW_HEIGHT)
    );

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glDisable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);

    glColor3f(r,g,b);

    glRasterPos3f(x, glutGet(GLUT_WINDOW_HEIGHT)-18-y, 0);

    int len = strlen(mensaje);

    for (int i=0; i<len; i++)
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

void MundoServidor::OnDraw()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    gluLookAt(
        0.0, 0, 17,
        0.0, 0.0, 0.0,
        0.0, 1.0, 0.0
    );

    char cad[100];

    sprintf(cad, "Jugador1: %d", puntos1);
    print(cad, 10, 0, 1, 1, 1);

    sprintf(cad, "Jugador2: %d", puntos2);
    print(cad, 650, 0, 1, 1, 1);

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
// Actualización del juego
//////////////////////////////////////////////////////////////////////

void MundoServidor::OnTimer(int value)
{
    // Actualizar memoria compartida
// Actualizar memoria compartida para el bot
datos->esfera = esfera;
datos->raqueta1 = jugador1;

// Aplicar la acción indicada por el bot
if(datos->accion == 1)
{
    jugador1.velocidad.y = 4;
}
else if(datos->accion == -1)
{
    jugador1.velocidad.y = -4;
}
else
{
    jugador1.velocidad.y = 0;
}
  
    // Movimiento de los elementos
jugador1.Mueve(0.025f);

pthread_mutex_lock(&mutex_comandos);
jugador2.Mueve(0.025f);
pthread_mutex_unlock(&mutex_comandos);

esfera.Mueve(0.025f);
    int i;

    for(i=0; i<paredes.size(); i++)
    {
        paredes[i].Rebota(esfera);
        paredes[i].Rebota(jugador1);
        paredes[i].Rebota(jugador2);
    }

    jugador1.Rebota(esfera);
    jugador2.Rebota(esfera);

    // Punto del jugador 2
    if(fondo_izq.Rebota(esfera))
    {
        esfera.centro.x=0;
        esfera.centro.y=rand()/(float)RAND_MAX;

        esfera.velocidad.x=2+2*rand()/(float)RAND_MAX;
        esfera.velocidad.y=2+2*rand()/(float)RAND_MAX;

        puntos2++;

        char mensaje[100];

        int longitud = snprintf(
            mensaje,
            sizeof(mensaje),
            "Jugador 2 marca 1 punto, lleva un total de %d puntos.\n",
            puntos2
        );

        if(longitud > 0 && longitud < sizeof(mensaje))
            write(fd_fifo, mensaje, longitud);
    }

    // Punto del jugador 1
    if(fondo_dcho.Rebota(esfera))
    {
        esfera.centro.x=0;
        esfera.centro.y=rand()/(float)RAND_MAX;

        esfera.velocidad.x=-2-2*rand()/(float)RAND_MAX;
        esfera.velocidad.y=-2-2*rand()/(float)RAND_MAX;

        puntos1++;

        char mensaje[100];

        int longitud = snprintf(
            mensaje,
            sizeof(mensaje),
            "Jugador 1 marca 1 punto, lleva un total de %d puntos.\n",
            puntos1
        );

        if(longitud > 0 && longitud < sizeof(mensaje))
            write(fd_fifo, mensaje, longitud);
    }

    // Enviar coordenadas al cliente
    char cad[200];

    sprintf(
        cad,
        "%f %f %f %f %f %f %f %f %f %f %d %d",
        esfera.centro.x,
        esfera.centro.y,
        jugador1.x1,
        jugador1.y1,
        jugador1.x2,
        jugador1.y2,
        jugador2.x1,
        jugador2.y1,
        jugador2.x2,
        jugador2.y2,
        puntos1,
        puntos2
    );

    write(fd_coordenadas, cad, strlen(cad)+1);
}

//////////////////////////////////////////////////////////////////////
// Recepción de comandos del cliente
//////////////////////////////////////////////////////////////////////

void MundoServidor::RecibeComandosJugador()
{
    // Abrir FIFO para recibir las teclas del cliente
    fd_comandos = open("fifo_comandos", O_RDONLY);

    if(fd_comandos < 0)
    {
        perror("Error abriendo FIFO de comandos");
        return;
    }

    while(1)
    {
        unsigned char key;

int n = read(fd_comandos, &key, 1);

if(n == 0)
{
    break;
}

if(n < 0)
{
    if(errno == EINTR)
        continue;

    perror("Error leyendo FIFO de comandos");
    break;
}
        pthread_mutex_lock(&mutex_comandos);

        if(key == 'l')
        {
            jugador2.velocidad.y = -4;
        }
        else if(key == 'o')
        {
            jugador2.velocidad.y = 4;
        }
        else if(key == 'L' && jugador2.velocidad.y == -4)
        {
            jugador2.velocidad.y = 0;
        }
        else if(key == 'O' && jugador2.velocidad.y == 4)
        {
            jugador2.velocidad.y = 0;
        }

        pthread_mutex_unlock(&mutex_comandos);
    }
}
