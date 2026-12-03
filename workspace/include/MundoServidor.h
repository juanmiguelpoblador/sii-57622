#ifndef MUNDOSERVIDOR_H
#define MUNDOSERVIDOR_H

#include <vector>
#include <pthread.h>

#include "Plano.h"
#include "Esfera.h"
#include "Raqueta.h"
#include "DatosMemCompartida.h"

class MundoServidor
{
public:

    MundoServidor();
    virtual ~MundoServidor();

    void Init();
    void InitGL();
    void OnDraw();
    void OnTimer(int value);

    void RecibeComandosJugador();

    // Elementos del juego
    Esfera esfera;
    std::vector<Plano> paredes;

    Plano fondo_izq;
    Plano fondo_dcho;

    Raqueta jugador1;
    Raqueta jugador2;

    int puntos1;
    int puntos2;

    // Memoria compartida
    DatosMemCompartida *datos;

    // FIFO del logger
    int fd_fifo;

    // FIFO de coordenadas (servidor -> cliente)
    int fd_coordenadas;

    // FIFO de comandos (cliente -> servidor)
    int fd_comandos;

    // Hilo de recepción de comandos

    pthread_t thid1;
pthread_mutex_t mutex_comandos;

};

#endif
