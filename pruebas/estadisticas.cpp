#include <cmath>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include "../src/bloques.h"
#include "../src/primer_ajuste.h"
#include "../src/simulador.h"

static int fallas = 0;

static void revisar(bool ok, int prueba) {
    std::cout << (ok ? "OK    Prueba " : "FALLA Prueba ") << prueba << '\n';
    if (!ok) {
        ++fallas;
    }
}

int main() {
    {
        const std::vector<Bloque> b = leerBloques("[1,512,10][0,512,0][0,1024,0] | [0,2048,0]");
        const bool ok = b.size() == 4 && b[0].id == 1 && b[0].tamano == 512 && b[0].cuanto == 10
            && b[1].id == 0 && b[3].tamano == 2048 && tamanoTotal(b) == 4096 && tamanoOcupado(b) == 512;
        revisar(ok, 1);
    }

    PrimerAjuste memoria(1024);
    Generador generador({{1, 512, 3}, {2, 256, 1}, {3, 1000, 1}});
    Simulador simulador(memoria, generador, 1);
    std::streambuf* consola = std::cout.rdbuf();
    std::ostringstream salida;
    std::cout.rdbuf(salida.rdbuf());

    simulador.ciclo();
    const Ciclo primero = simulador.ultimo();
    const bool listoTrasEntrar = simulador.procesoListo() != nullptr && simulador.procesoListo()->id == 2;
    simulador.ciclo();
    simulador.ciclo();
    const Ciclo tercero = simulador.ultimo();
    const int atendidosTercero = simulador.atendidos();
    const bool listoEnEspera = simulador.procesoListo() != nullptr && simulador.procesoListo()->id == 3;
    simulador.ciclo();
    const int atendidosCuarto = simulador.atendidos();
    const double ocupacionCuarto = simulador.ocupacion();
    simulador.ciclo();
    const Ciclo quinto = simulador.ultimo();
    const bool sinListo = simulador.procesoListo() == nullptr;

    std::cout.rdbuf(consola);

    revisar(primero.numero == 1 && primero.entro && !primero.espera && primero.entra.id == 1
            && primero.memoriaInicial == "[1,512,3][0,512,0]" && primero.atendio && primero.atendido.cuanto == 3
            && primero.lista.size() == 1 && primero.lista[0].cuanto == 2 && !primero.descargo
            && primero.memoriaFinal == "[1,512,2][0,512,0]" && listoTrasEntrar, 2);
    revisar(tercero.numero == 3 && !tercero.entro && tercero.espera && tercero.atendido.id == 2
            && tercero.lista.size() == 1 && tercero.lista[0].id == 1 && tercero.lista[0].cuanto == 1
            && tercero.descargo && tercero.condenso
            && tercero.memoriaDescarga == "[1,512,1][0,256,0][0,256,0]"
            && tercero.memoriaFinal == "[1,512,1][0,512,0]" && atendidosTercero == 1 && listoEnEspera, 3);
    revisar(atendidosCuarto == 2 && std::fabs(ocupacionCuarto - 62.5) < 1e-9, 4);
    revisar(quinto.entro && quinto.entra.id == 3 && quinto.memoriaInicial == "[3,1000,1][0,24,0]"
            && quinto.memoriaFinal == "[0,1024,0]" && simulador.atendidos() == 3 && sinListo, 5);

    std::cout << (fallas ? "Hay fallas\n" : "Todo bien\n");
    return fallas ? 1 : 0;
}
