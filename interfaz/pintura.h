#pragma once
#ifndef UNICODE
#define UNICODE
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <string>

const COLORREF FONDO = RGB(188, 188, 188), BLANCO = RGB(255, 255, 255), NEGRO = RGB(10, 10, 10);
const COLORREF LUZ = RGB(226, 226, 226), SOMBRA = RGB(128, 128, 128), OSCURO = RGB(64, 64, 64);
const COLORREF ROJO = RGB(150, 30, 40), CAFE = RGB(72, 34, 38), TINTA = RGB(40, 34, 34);
const COLORREF VERDE = RGB(104, 153, 91), VERDE_TEXTO = RGB(30, 96, 44), ROSA = RGB(252, 207, 208);
const COLORREF ROSA_TEXTO = RGB(98, 58, 60), GRIS_TEXTO = RGB(106, 72, 76), APAGADO = RGB(132, 124, 124);
const COLORREF BOTON_ROJO = RGB(214, 125, 122), ELEGIDO = RGB(226, 226, 226);

struct Escala {
    double origenX = 0, origenY = 0, k = 1, ox = 0, oy = 0;
    int x(double v) const { return static_cast<int>(std::lround((v - origenX) * k + ox)); }
    int y(double v) const { return static_cast<int>(std::lround((v - origenY) * k + oy)); }
    int t(double v) const { return std::max(1, static_cast<int>(std::lround(v * k))); }
    RECT r(double x0, double y0, double x1, double y1) const { return RECT{x(x0), y(y0), x(x1), y(y1)}; }
};

enum Alineacion { IZQUIERDA, CENTRO, DERECHA };

Escala ajustar(const RECT& cliente, double x0, double y0, double x1, double y1);
HFONT fuente(int alto, bool negrita = true, int angulo = 0);
void soltarFuentes();
int anchoTexto(HDC hdc, const std::wstring& texto, int alto, bool negrita = true);
int anchoVertical(HDC hdc, const std::wstring& texto, int alto);
int altoQueCabe(HDC hdc, const std::wstring& texto, int ancho, int altoMaximo, bool negrita = true);
void escribir(HDC hdc, const std::wstring& texto, int x, int y, int alto, COLORREF color, Alineacion alineacion = IZQUIERDA, bool negrita = true);
void escribirVertical(HDC hdc, const std::wstring& texto, int x, int y, int alto, COLORREF color);
void rellenar(HDC hdc, const RECT& r, COLORREF color);
void bisel(HDC hdc, const RECT& r, int grosor, COLORREF arriba, COLORREF abajo);
void contorno(HDC hdc, const RECT& r, int grosor, COLORREF color);
void relieve(HDC hdc, const RECT& r, int grosor, bool hundido);
void circulo(HDC hdc, int cx, int cy, int radio, COLORREF relleno, COLORREF linea, int grosor);
void triangulo(HDC hdc, POINT a, POINT b, POINT c, COLORREF color);
RECT encoger(const RECT& r, int n);
bool dentro(const RECT& r, POINT p);
