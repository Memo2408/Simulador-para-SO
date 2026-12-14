#ifdef _WIN32
#include <windows.h>
#include <conio.h>
#endif
#include <cmath>
#include <iostream>
#include "memoria.h"
#include "generador.h"
#include "primer_ajuste.h"
#include "buddy.h"
#include "simulador.h"
#include "menu.h"

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    Configuracion c = pedirConfiguracion();
    Memoria* memoria = nullptr;
    if (c.algoritmo == 1) {
        memoria = new PrimerAjuste(c.memoriaKB);
    } else {
        memoria = new Buddy(c.memoriaKB);
    }
    Generador generador(c.maxTamano, c.maxCuanto);
    Simulador simulador(*memoria, generador, c.cuantoSistema);
    simulador.ponerPausa(c.pausa);
    simulador.correr();
    std::cout << "Estadísticas\n";
    std::cout << "Número total de procesos atendidos (terminados): " << simulador.atendidos() << '\n';
    std::cout << "Porcentaje de ocupación de memoria (promedio): " << std::lround(simulador.ocupacion()) << " %\n";
#ifdef _WIN32
    std::cout << "\nPresione una tecla para salir.";
    std::cout.flush();
    while (_kbhit()) {
        _getch();
    }
    _getch();
    std::cout << '\n';
#endif
    delete memoria;
    return 0;
}
