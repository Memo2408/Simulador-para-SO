#pragma once
#include <string>
#include <vector>
#include "estado.h"
#include "pintura.h"

struct Lienzo {
    double origenX = 0, origenY = 0, kx = 1, ky = 1, ox = 0, oy = 0;
    int x(double v) const { return static_cast<int>(std::lround((v - origenX) * kx + ox)); }
    int y(double v) const { return static_cast<int>(std::lround((v - origenY) * ky + oy)); }
    int t(double v) const { return std::max(1, static_cast<int>(std::lround(v * std::min(kx, ky)))); }
    RECT r(double x0, double y0, double x1, double y1) const { return RECT{x(x0), y(y0), x(x1), y(y1)}; }
};

const double ALTO_PRINCIPAL = 850, ANCHO_LATERAL = 260, ALTO_ESTADISTICAS = 470, ALTO_INDICADORES = 355;

Lienzo escalaPrincipal(const RECT& cliente);
Lienzo escalaIndicadores(const RECT& cliente);
Lienzo escalaEstadisticas(const RECT& cliente);
int botonEn(const Lienzo& g, POINT p);
int memoriaEn(const Lienzo& g, POINT p);
int velocidadEn(const Lienzo& g, POINT p);
RECT campo(const Lienzo& g, int indice);
bool sobreBloque(POINT p);
bool rodarLista(POINT p, int pasos);
bool clicLista(POINT p);
void pintarPrincipal(HDC hdc, const RECT& cliente, const Estado& e, POINT raton);
void pintarIndicadores(HDC hdc, const RECT& cliente, const Estado& e);
void pintarEstadisticas(HDC hdc, const RECT& cliente, const Estado& e);
