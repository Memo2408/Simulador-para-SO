#pragma once
#include <string>
#include <vector>
#include "estado.h"
#include "pintura.h"

Escala escalaPrincipal(const RECT& cliente);
Escala escalaIndicadores(const RECT& cliente);
Escala escalaEstadisticas(const RECT& cliente);
int botonEn(const Escala& g, POINT p);
int memoriaEn(const Escala& g, POINT p);
int velocidadEn(const Escala& g, POINT p);
RECT campo(const Escala& g, int indice);
bool sobreBloque(POINT p);
void pintarPrincipal(HDC hdc, const RECT& cliente, const Estado& e, POINT raton);
void pintarIndicadores(HDC hdc, const RECT& cliente, const Estado& e);
void pintarEstadisticas(HDC hdc, const RECT& cliente, const Estado& e);
