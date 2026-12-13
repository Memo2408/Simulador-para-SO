#include "pintura.h"

#include <map>
#include <tuple>

static std::map<std::tuple<int, bool, int>, HFONT> fuentes;

Escala ajustar(const RECT& c, double x0, double y0, double x1, double y1) {
    const double ancho = c.right - c.left, alto = c.bottom - c.top, k = std::max(0.2, std::min(ancho / (x1 - x0), alto / (y1 - y0)));
    return Escala{x0, y0, k, c.left + (ancho - (x1 - x0) * k) / 2, c.top + (alto - (y1 - y0) * k) / 2};
}

HFONT fuente(int alto, bool negrita, int angulo) {
    alto = std::max(6, alto);
    HFONT& f = fuentes[std::make_tuple(alto, negrita, angulo)];
    if (f == nullptr) {
        const DWORD calidad = angulo == 0 ? CLEARTYPE_QUALITY : alto < 9 ? NONANTIALIASED_QUALITY : ANTIALIASED_QUALITY;
        f = CreateFontW(-alto, 0, angulo, angulo, negrita ? FW_BOLD : FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS, calidad, FIXED_PITCH | FF_MODERN, L"Consolas");
    }
    return f;
}

void soltarFuentes() { for (auto& par : fuentes) { DeleteObject(par.second); } }

static SIZE medir(HDC hdc, const std::wstring& texto, HFONT f) {
    HGDIOBJ anterior = SelectObject(hdc, f);
    SIZE m{0, 0};
    GetTextExtentPoint32W(hdc, texto.c_str(), static_cast<int>(texto.size()), &m);
    SelectObject(hdc, anterior);
    return m;
}

static void poner(HDC hdc, const std::wstring& texto, int x, int y, HFONT f, COLORREF color) {
    HGDIOBJ anterior = SelectObject(hdc, f);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, color);
    SetTextAlign(hdc, TA_LEFT | TA_TOP);
    TextOutW(hdc, x, y, texto.c_str(), static_cast<int>(texto.size()));
    SelectObject(hdc, anterior);
}

int anchoTexto(HDC hdc, const std::wstring& texto, int alto, bool negrita) { return medir(hdc, texto, fuente(alto, negrita)).cx; }

int anchoVertical(HDC hdc, const std::wstring& texto, int alto) {
    const int previo = SetTextCharacterExtra(hdc, 1);
    const int ancho = std::max<int>(medir(hdc, texto, fuente(alto, true, 900)).cx, anchoTexto(hdc, texto, alto, true));
    SetTextCharacterExtra(hdc, previo);
    return ancho;
}

int altoQueCabe(HDC hdc, const std::wstring& texto, int ancho, int altoMaximo, bool negrita) {
    int alto = std::max(6, altoMaximo);
    while (alto > 6 && anchoTexto(hdc, texto, alto, negrita) > ancho) { --alto; }
    return alto;
}

void escribir(HDC hdc, const std::wstring& texto, int x, int y, int alto, COLORREF color, Alineacion alineacion, bool negrita) {
    const SIZE m = medir(hdc, texto, fuente(alto, negrita));
    const int izquierda = alineacion == CENTRO ? x - m.cx / 2 : alineacion == DERECHA ? x - m.cx : x;
    poner(hdc, texto, izquierda, y - m.cy / 2, fuente(alto, negrita), color);
}

void escribirVertical(HDC hdc, const std::wstring& texto, int x, int y, int alto, COLORREF color) {
    const int previo = SetTextCharacterExtra(hdc, 1);
    const SIZE m = medir(hdc, texto, fuente(alto, true, 900));
    poner(hdc, texto, x - m.cy / 2, y + m.cx / 2, fuente(alto, true, 900), color);
    SetTextCharacterExtra(hdc, previo);
}

void rellenar(HDC hdc, const RECT& r, COLORREF color) {
    if (r.right <= r.left || r.bottom <= r.top) { return; }
    const COLORREF anterior = SetBkColor(hdc, color);
    ExtTextOutW(hdc, 0, 0, ETO_OPAQUE, &r, L"", 0, nullptr);
    SetBkColor(hdc, anterior);
}

void bisel(HDC hdc, const RECT& r, int grosor, COLORREF arriba, COLORREF abajo) {
    for (int i = 0; i < grosor; ++i) {
        const RECT a = encoger(r, i);
        if (a.right - a.left < 2 || a.bottom - a.top < 2) { return; }
        rellenar(hdc, RECT{a.left, a.bottom - 1, a.right, a.bottom}, abajo);
        rellenar(hdc, RECT{a.right - 1, a.top, a.right, a.bottom}, abajo);
        rellenar(hdc, RECT{a.left, a.top, a.right - 1, a.top + 1}, arriba);
        rellenar(hdc, RECT{a.left, a.top, a.left + 1, a.bottom - 1}, arriba);
    }
}

void contorno(HDC hdc, const RECT& r, int grosor, COLORREF color) { bisel(hdc, r, grosor, color, color); }

void relieve(HDC hdc, const RECT& r, int grosor, bool hundido) {
    const int exterior = std::max(1, grosor / 2), interior = std::max(1, grosor - exterior);
    bisel(hdc, r, exterior, hundido ? SOMBRA : BLANCO, hundido ? BLANCO : OSCURO);
    bisel(hdc, encoger(r, exterior), interior, hundido ? OSCURO : LUZ, hundido ? LUZ : SOMBRA);
}

void circulo(HDC hdc, int cx, int cy, int radio, COLORREF relleno, COLORREF linea, int grosor) {
    HGDIOBJ pluma = SelectObject(hdc, CreatePen(PS_SOLID, grosor, linea));
    HGDIOBJ brocha = SelectObject(hdc, CreateSolidBrush(relleno));
    Ellipse(hdc, cx - radio, cy - radio, cx + radio + 1, cy + radio + 1);
    DeleteObject(SelectObject(hdc, pluma));
    DeleteObject(SelectObject(hdc, brocha));
}

void triangulo(HDC hdc, POINT a, POINT b, POINT c, COLORREF color) {
    HGDIOBJ pluma = SelectObject(hdc, CreatePen(PS_SOLID, 1, color));
    HGDIOBJ brocha = SelectObject(hdc, CreateSolidBrush(color));
    const POINT puntos[3] = {a, b, c};
    Polygon(hdc, puntos, 3);
    DeleteObject(SelectObject(hdc, pluma));
    DeleteObject(SelectObject(hdc, brocha));
}

RECT encoger(const RECT& r, int n) { return RECT{r.left + n, r.top + n, r.right - n, r.bottom - n}; }

bool dentro(const RECT& r, POINT p) { return p.x >= r.left && p.x < r.right && p.y >= r.top && p.y < r.bottom; }
