#ifndef MUNDOCLIENTE_H
#define MUNDOCLIENTE_H

#include <vector>
#include "Plano.h"
#include "Esfera.h"
#include "Raqueta.h"

class MundoCliente
{
public:

    MundoCliente();
    virtual ~MundoCliente();

    void Init();
    void InitGL();
    void OnDraw();
    void OnTimer(int value);
    void OnKeyboardDown(unsigned char key, int x, int y);

void OnKeyboardUp(unsigned char key, int x, int y);

    Esfera esfera;
    std::vector<Plano> paredes;

    Plano fondo_izq, fondo_dcho;

    Raqueta jugador1, jugador2;

    int puntos1, puntos2;

    int fd_coordenadas;
    int fd_comandos;
};

#endif
