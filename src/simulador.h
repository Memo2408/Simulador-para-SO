#pragma once
#include <deque>
#include <string>
#include <vector>
#include "memoria.h"
#include "generador.h"

struct Ciclo {
    int numero = 0;
    bool entro = false;
    bool espera = false;
    Proceso entra{0, 0, 0};
    std::string memoriaInicial;
    bool atendio = false;
    Proceso atendido{0, 0, 0};
    std::vector<Proceso> lista;
    bool descargo = false;
    std::string memoriaDescarga;
    bool condenso = false;
    std::string memoriaFinal;
};

class Simulador {
public:
    Simulador(Memoria& memoria, Generador& generador, int cuantoSistema);
    ~Simulador();
    void correr();
    void ciclo();
    void agregar(Proceso* p);
    void ponerPausa(int milisegundos);
    const Ciclo& ultimo() const;
    const Proceso* procesoListo() const;
    int atendidos() const;
    double ocupacion() const;
private:
    void cerrarCiclo();

    Memoria& memoria;
    Generador& generador;
    int cuantoSistema;
    int pausa = 500;
    std::deque<Proceso*> lista;
    Proceso* listo = nullptr;
    Ciclo actual;
    int ciclos = 0;
    int terminados = 0;
    double sumaOcupacion = 0;
};
