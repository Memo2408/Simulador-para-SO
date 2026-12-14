#pragma once
#include "../src/simulador.h"

enum Boton { NINGUNO, PRIMER_AJUSTE, BUDDY_SYSTEM, INICIAR, TERMINAR };

struct Estado {
    int algoritmo = 0, memoriaMB = 0, velocidad = 0, atendidos = 0, presionado = NINGUNO;
    bool corriendo = false, terminado = false, hayCiclo = false, hayListo = false, hayEstadisticas = false, buddy = false;
    double ocupacion = 0;
    Ciclo ciclo;
    Proceso listo{0, 0, 0};
};
