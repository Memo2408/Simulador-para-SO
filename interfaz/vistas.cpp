#include "vistas.h"

#include <map>

#include "../src/bloques.h"

static const double OPCION_X[3] = {1158, 1232, 1302}, CAMPO_Y0[3] = {124, 153, 187}, CAMPO_Y1[3] = {148, 178, 211};
static const double BOTONES[5][4] = {{0, 0, 0, 0}, {387, 124, 615, 183}, {628, 124, 842, 183}, {441, 196, 797, 288}, {1428, 812, 1548, 898}};
static const int MEMORIAS[4] = {0, 1, 4, 8}, LEGIBLE = 10, NITIDA = 8, BLOQUE_MINIMO = 12, LETRA_LISTA = 7;
static const COLORREF GRIS_BLOQUE = RGB(186, 186, 186), GRIS_SOBRANTE = RGB(218, 218, 218);
static const COLORREF VERDE_SOBRANTE = RGB(174, 206, 164), AVISO = RGB(255, 255, 225), SOMBRA_BLOQUE = RGB(88, 88, 88);

struct Barra { double marcoX0, marcoY0, marcoX1, marcoY1, x0, y0, x1, y1, escalaY, letra; };
static const Barra ARRIBA = {368, 431, 1548, 524, 377, 440, 1539, 515, 539, 25};
static const Barra ABAJO = {368, 825, 1416, 897, 377, 834, 1407, 888, 910, 23};

struct Pendiente { int cx; std::wstring texto; };
struct Zona { RECT r; std::wstring texto; };
static std::vector<Zona> zonas;

static std::wstring numero(int n) { return std::to_wstring(n); }

Lienzo escalaPrincipal(const RECT& c) {
    const double ancho = c.right - c.left, alto = c.bottom - c.top, k = std::max(0.2, std::min(ancho / 1196, alto / ALTO_PRINCIPAL));
    const double kx = std::clamp(ancho / 1196, k, k * 1.6);
    return Lienzo{360, 96, kx, k, c.left + (ancho - 1196 * kx) / 2, c.top + (alto - ALTO_PRINCIPAL * k) / 2};
}

static Lienzo lateral(const RECT& c, double alto) {
    const Escala e = ajustar(c, 0, 0, ANCHO_LATERAL, alto);
    return Lienzo{0, 0, e.k, e.k, e.ox, e.oy};
}

Lienzo escalaIndicadores(const RECT& c) { return lateral(c, ALTO_INDICADORES); }
Lienzo escalaEstadisticas(const RECT& c) { return lateral(c, ALTO_ESTADISTICAS); }

static RECT rectBoton(const Lienzo& g, int b) { const double* v = BOTONES[b]; return g.r(v[0], v[1], v[2], v[3]); }

int botonEn(const Lienzo& g, POINT p) {
    for (int b = PRIMER_AJUSTE; b <= TERMINAR; ++b) { if (dentro(rectBoton(g, b), p)) { return b; } }
    return NINGUNO;
}

static int opcionEn(const Lienzo& g, POINT p, double y, double ancho) {
    for (int i = 0; i < 3; ++i) { if (dentro(g.r(OPCION_X[i] - 6, y - 13, OPCION_X[i] + ancho, y + 13), p)) { return i + 1; } }
    return 0;
}

int memoriaEn(const Lienzo& g, POINT p) { return MEMORIAS[opcionEn(g, p, 250, 66)]; }
int velocidadEn(const Lienzo& g, POINT p) { return opcionEn(g, p, 278, 44); }

static RECT marcoCampo(const Lienzo& g, int i) { return g.r(1360, CAMPO_Y0[i], i == 0 ? 1402 : 1455, CAMPO_Y1[i]); }
RECT campo(const Lienzo& g, int i) { return encoger(marcoCampo(g, i), g.t(2)); }

static void caja(HDC hdc, const RECT& r, COLORREF cara, int grosor) { rellenar(hdc, r, cara); relieve(hdc, r, grosor, true); }

static void celda(HDC hdc, const Lienzo& g, const RECT& r, const std::wstring& texto, int letra) {
    caja(hdc, r, BLANCO, std::max(2, g.t(2.5)));
    escribir(hdc, texto, (r.left + r.right) / 2, (r.top + r.bottom) / 2, letra, NEGRO, CENTRO);
}

static void boton(HDC hdc, const Lienzo& g, int b, const std::wstring& texto, double letra, bool hundido, COLORREF cara, COLORREF tinta, double negro, const std::wstring& abajo = L"") {
    const RECT r = rectBoton(g, b), c = encoger(r, g.t(negro));
    const int d = hundido ? g.t(1.5) : 0;
    rellenar(hdc, r, NEGRO);
    rellenar(hdc, c, cara);
    relieve(hdc, c, g.t(4), hundido);
    const int ancho = c.right - c.left - g.t(16), cx = (c.left + c.right) / 2 + d, cy = (c.top + c.bottom) / 2 + d;
    if (abajo.empty()) { escribir(hdc, texto, cx, cy, altoQueCabe(hdc, texto, ancho, g.t(letra)), tinta, CENTRO); return; }
    const int h = std::min(altoQueCabe(hdc, texto, ancho, g.t(letra)), altoQueCabe(hdc, abajo, ancho, g.t(letra)));
    escribir(hdc, texto, cx, cy - h * 3 / 5, h, tinta, CENTRO);
    escribir(hdc, abajo, cx, cy + h * 3 / 5, h, tinta, CENTRO);
}

static void opcion(HDC hdc, const Lienzo& g, double x, double y, bool marcada, const std::wstring& texto, COLORREF tinta) {
    circulo(hdc, g.x(x + 8), g.y(y), g.t(8), BLANCO, tinta, g.t(1.6));
    if (marcada) { circulo(hdc, g.x(x + 8), g.y(y), std::max(2, g.t(3.4)), tinta, tinta, 1); }
    escribir(hdc, texto, g.x(x + 20), g.y(y), g.t(22), tinta);
}

static void dosLineas(HDC hdc, const Lienzo& g, const RECT& r, const Proceso& p, COLORREF color) {
    const std::wstring arriba = L"P" + numero(p.id) + L" " + numero(p.tamano) + L" KB", abajo = L"CUANTO " + numero(p.cuanto);
    const int ancho = r.right - r.left - g.t(18), cx = (r.left + r.right) / 2, cy = (r.top + r.bottom) / 2;
    escribir(hdc, arriba, cx, cy - g.t(11), altoQueCabe(hdc, arriba, ancho, g.t(25)), color, CENTRO);
    escribir(hdc, abajo, cx, cy + g.t(12), altoQueCabe(hdc, abajo, ancho, g.t(20)), color, CENTRO);
}

static void flechaLado(HDC hdc, const Lienzo& g, int x0, int x1, int y) {
    const int grosor = std::max(3, g.t(7)), ala = g.t(10.5), base = x1 < x0 ? x1 + g.t(12) : x1 - g.t(12);
    rellenar(hdc, RECT{std::min(x0, base - 1), y - grosor / 2, std::max(x0, base + 1), y - grosor / 2 + grosor}, NEGRO);
    triangulo(hdc, POINT{base, y - ala}, POINT{base, y + ala}, POINT{x1, y}, NEGRO);
}

static void pintarConfiguracion(HDC hdc, const Lienzo& g, const Estado& e) {
    static const wchar_t* const ETIQUETAS[3] = {L"CUANTO ASIGNADO A CADA PROCESO", L"TAMAÑO MAXIMO DE MEMORIA DE PROCESO(KB)", L"TAMAÑO MAXIMO DEL CUANTO DE PROCESAMIENTO"};
    static const double ETIQUETA_Y[3] = {140, 166, 198};
    for (int b = PRIMER_AJUSTE; b <= BUDDY_SYSTEM; ++b) {
        const bool elegido = e.algoritmo == b;
        boton(hdc, g, b, b == PRIMER_AJUSTE ? L"PRIMER AJUSTE" : L"BUDDY SYSTEM", 23.5, elegido || e.presionado == b, elegido ? ELEGIDO : FONDO, e.corriendo && !elegido ? APAGADO : ROJO, 4);
    }
    boton(hdc, g, INICIAR, L"INICIAR SIMULACION", 32, e.corriendo || e.presionado == INICIAR, FONDO, e.corriendo ? APAGADO : ROJO, 5);
    bisel(hdc, g.r(845, 107, 1495, 228), g.t(2), SOMBRA, BLANCO);
    bisel(hdc, g.r(850, 117, 1345, 218), g.t(2), BLANCO, SOMBRA);
    const int letra = altoQueCabe(hdc, ETIQUETAS[2], g.x(1342) - g.x(858), g.t(22));
    for (int i = 0; i < 3; ++i) {
        escribir(hdc, ETIQUETAS[i], g.x(858), g.y(ETIQUETA_Y[i]), letra, ROJO);
        caja(hdc, marcoCampo(g, i), BLANCO, g.t(2));
    }
    escribir(hdc, L"TAMAÑO DE LA MEMORIA:", g.x(862), g.y(250), g.t(21.5), ROJO);
    for (int i = 0; i < 3; ++i) {
        const bool marcada = e.memoriaMB == MEMORIAS[i + 1];
        opcion(hdc, g, OPCION_X[i], 250, marcada, numero(MEMORIAS[i + 1]) + L"MB", e.corriendo && !marcada ? APAGADO : TINTA);
    }
    escribir(hdc, L"VELOCIDAD DE SIMULACION:", g.x(862), g.y(278), g.t(21.5), ROJO);
    for (int i = 0; i < 3; ++i) { opcion(hdc, g, OPCION_X[i], 278, e.velocidad == i + 1, numero(i + 1), TINTA); }
    const std::wstring rango = L"(1 LENTA, 3 RAPIDA)";
    escribir(hdc, rango, g.x(1352), g.y(278), altoQueCabe(hdc, rango, g.x(1543) - g.x(1352), g.t(17)), GRIS_TEXTO);
}

static std::vector<int> repartir(const Bloque* b, int n, int x0, int x1, int minimo) {
    minimo = std::min(minimo, (x1 - x0) / std::max(1, n));
    std::vector<bool> chico(n, false);
    double libre = x1 - x0, resto = 0;
    for (bool cambio = true; cambio;) {
        cambio = false;
        libre = x1 - x0;
        resto = 0;
        for (int k = 0; k < n; ++k) { if (chico[k]) { libre -= minimo; } else { resto += b[k].tamano; } }
        for (int k = 0; k < n; ++k) { if (!chico[k] && b[k].tamano * libre < minimo * resto) { chico[k] = cambio = true; } }
    }
    std::vector<int> x(n + 1, x0);
    double suma = 0;
    for (int k = 0; k < n; ++k) {
        suma += chico[k] || resto <= 0 ? minimo : b[k].tamano * libre / resto;
        x[k + 1] = x0 + static_cast<int>(std::lround(suma));
    }
    x[n] = x1;
    return x;
}

static bool apilar(HDC hdc, const RECT& r, const std::wstring& texto, int izquierda, int derecha) {
    static const char* const FORMAS[11] = {".#.#.##.##.#.#.", ".#.##..#..#..#.", "##...#.#.#..###", "##...#.#...###.", "..#.###.####..#", "####..##...###.", ".#.#..##.#.#.#.", "###..#.#..#..#.", ".#.#.#.#.#.#.#.", ".#.#.#.##..#.#.", "##.#.###.#..#.."};
    int alto = -1;
    for (wchar_t c : texto) { alto += c == L' ' ? 3 : 6; }
    if (derecha - izquierda < 3 || alto > r.bottom - r.top - 4) { return false; }
    const int x = izquierda + (derecha - izquierda - 3) / 2;
    int y = (r.top + r.bottom - alto) / 2;
    for (wchar_t c : texto) {
        const char* forma = c == L'P' ? FORMAS[10] : c >= L'0' && c <= L'9' ? FORMAS[c - L'0'] : nullptr;
        for (int i = 0; forma != nullptr && i < 15; ++i) {
            if (forma[i] == '#') { rellenar(hdc, RECT{x + i % 3, y + i / 3, x + i % 3 + 1, y + i / 3 + 1}, NEGRO); }
        }
        y += forma == nullptr ? 3 : 6;
    }
    return true;
}

static bool rotular(HDC hdc, const Lienzo& g, const RECT& r, const std::wstring& arriba, const std::wstring& abajo, bool hueco, double letra, int reservado) {
    const int ancho = r.right - r.left, cx = (r.left + r.right) / 2, cy = (r.top + r.bottom) / 2;
    const int util = ancho - 2 * std::max(3, ancho / 12), maximo = g.t(letra);
    int h = util > 0 ? altoQueCabe(hdc, abajo, util, maximo) : 0;
    if (h > 0 && !hueco) { h = std::min(h, altoQueCabe(hdc, arriba, util, maximo)); }
    if (h >= LEGIBLE) {
        const int chica = hueco ? altoQueCabe(hdc, arriba, util, std::min(h, std::max(LEGIBLE, g.t(15)))) : h;
        if (chica >= LEGIBLE) { escribir(hdc, arriba, cx, cy - h * 11 / 20, chica, NEGRO, CENTRO); }
        escribir(hdc, abajo, cx, chica >= LEGIBLE ? cy + chica * 11 / 20 : cy, h, NEGRO, CENTRO);
        return true;
    }
    const std::wstring completo = hueco ? abajo : arriba + L" " + abajo, breve = hueco ? abajo : arriba;
    if (ancho <= NITIDA) {
        const int izquierda = r.left + (hueco ? reservado : ancho >= 5 ? 1 : 0), derecha = hueco ? r.right : r.right - 1;
        return apilar(hdc, r, completo, izquierda, derecha) || apilar(hdc, r, breve, izquierda, derecha);
    }
    const int mayor = ancho >= 14 ? std::min(g.t(16), static_cast<int>((ancho - 3) / 1.17)) : NITIDA;
    for (const std::wstring& texto : {completo, breve}) {
        for (int alto = mayor; alto >= NITIDA; --alto) {
            if (anchoVertical(hdc, texto, alto) <= r.bottom - r.top - 6) {
                escribirVertical(hdc, texto, (r.left + reservado + r.right) / 2, cy, alto, NEGRO);
                return true;
            }
        }
    }
    return false;
}

static void cuadro(HDC hdc, const Lienzo& g, const Barra& ba, double x0, double x1, int izquierda, int derecha) {
    const RECT area{izquierda, g.y(ba.y0), derecha, g.y(ba.y1)};
    caja(hdc, g.r(x0, ba.marcoY0, x1, ba.marcoY1), FONDO, g.t(4));
    contorno(hdc, encoger(area, -g.t(2)), g.t(2), NEGRO);
    rellenar(hdc, area, BLANCO);
}

static bool pintarBloque(HDC hdc, const Lienzo& g, const RECT& r, const Bloque& bl, bool separar, int nuevo, int atendido, int real, double letra) {
    const int w = r.right - r.left, raya = separar ? g.t(1.5) : 0;
    const bool verde = bl.id == nuevo;
    if (bl.id == 0) {
        rellenar(hdc, RECT{r.left, r.top, r.left + raya, r.bottom}, NEGRO);
        return rotular(hdc, g, r, L"HUECO", numero(bl.tamano), true, letra, raya);
    }
    rellenar(hdc, r, verde ? VERDE : GRIS_BLOQUE);
    if (w < 8) {
        rellenar(hdc, RECT{r.right - 1, r.top, r.right, r.bottom}, SOMBRA_BLOQUE);
    } else {
        if (real < bl.tamano) {
            const int usado = std::max(1, static_cast<int>(std::lround(1.0 * w * real / bl.tamano)));
            rellenar(hdc, RECT{r.left + usado, r.top, r.right, r.bottom}, verde ? VERDE_SOBRANTE : GRIS_SOBRANTE);
        }
        bisel(hdc, r, w >= 14 ? g.t(2) : 1, verde ? RGB(168, 204, 158) : BLANCO, verde ? RGB(58, 98, 50) : SOMBRA_BLOQUE);
    }
    if (bl.id == atendido) { contorno(hdc, r, w >= 30 ? std::min(std::max(2, g.t(3)), std::max(3, w / 12)) : w >= 14 ? 2 : 1, NEGRO); }
    return rotular(hdc, g, r, L"P" + numero(bl.id), numero(bl.tamano), false, letra, 0);
}

static RECT barra(HDC hdc, const Lienzo& g, const Barra& ba, const std::string& memoria, bool buddy, int nuevo, int atendido, const std::map<int, int>& reales) {
    const std::vector<Bloque> b = leerBloques(memoria);
    const int total = tamanoTotal(b), n = static_cast<int>(b.size());
    const RECT area = g.r(ba.x0, ba.y0, ba.x1, ba.y1);
    RECT rectNuevo{0, 0, 0, 0};
    if (n == 0 || total <= 0) { caja(hdc, g.r(ba.marcoX0, ba.marcoY0, ba.marcoX1, ba.marcoY1), FONDO, g.t(4)); return rectNuevo; }
    int corte = 0;
    for (int i = 0, suma = 0; buddy && corte == 0 && i < n; ++i) { if (i > 0 && suma == total / 2) { corte = i; } suma += b[i].tamano; }
    const double medio = (ba.marcoX0 + ba.marcoX1) / 2;
    const int letra = g.t(15), escalaY = g.y(ba.escalaY);
    const std::wstring fin = numero(total) + L" KB";
    std::vector<std::pair<int, int>> ocupados = {{area.left, area.left + g.t(2) + anchoTexto(hdc, L"0 KB", letra)}, {area.right - anchoTexto(hdc, fin, letra), area.right}};
    std::vector<int> x;
    const int minimo = g.t(BLOQUE_MINIMO);
    if (corte == 0) {
        x = repartir(b.data(), n, area.left, area.right, minimo);
        cuadro(hdc, g, ba, ba.marcoX0, ba.marcoX1, area.left, area.right);
    } else {
        const int finIzquierda = g.x(medio - 12 - (ba.marcoX1 - ba.x1)), inicioDerecha = g.x(medio + 12 + (ba.x0 - ba.marcoX0));
        x = repartir(b.data(), corte, area.left, finIzquierda, minimo);
        const std::vector<int> derecha = repartir(b.data() + corte, n - corte, inicioDerecha, area.right, minimo);
        x.insert(x.end(), derecha.begin(), derecha.end());
        cuadro(hdc, g, ba, ba.marcoX0, medio - 12, area.left, finIzquierda);
        cuadro(hdc, g, ba, medio + 12, ba.marcoX1, inicioDerecha, area.right);
        rellenar(hdc, g.r(medio - 2.5, ba.marcoY0 - 4, medio + 2.5, ba.marcoY1 + 4), NEGRO);
        const std::wstring mitad = numero(total / 2);
        const int ancho = anchoTexto(hdc, mitad, letra);
        escribir(hdc, mitad, g.x(medio), escalaY, letra, NEGRO, CENTRO);
        ocupados.push_back({g.x(medio) - ancho / 2, g.x(medio) + ancho / 2});
    }
    escribir(hdc, L"0 KB", area.left + g.t(2), escalaY, letra, NEGRO);
    escribir(hdc, fin, area.right, escalaY, letra, NEGRO, DERECHA);

    std::vector<Pendiente> pendientes;
    for (int k = 0; k < n; ++k) {
        const int s = corte > 0 && k >= corte ? 1 : 0;
        const RECT r{x[k + s], area.top, x[k + s + 1], area.bottom};
        const Bloque& bl = b[k];
        if (r.right <= r.left) { continue; }
        const auto encontrado = reales.find(bl.id);
        const bool conReal = buddy && encontrado != reales.end();
        const int real = conReal ? encontrado->second : bl.tamano;
        const bool separar = bl.id == 0 && k > 0 && k != corte && b[k - 1].id == 0;
        const bool listo = pintarBloque(hdc, g, r, bl, separar, nuevo, atendido, real, ba.letra);
        const std::wstring nombre = bl.id == 0 ? L"HUECO" : L"P" + numero(bl.id);
        const std::wstring kb = (conReal ? numero(real) + L" KB EN BLOQUE DE " : L"") + numero(bl.tamano) + L" KB";
        zonas.push_back({r, bl.id == 0 ? L"HUECO DE " + kb : nombre + L": " + kb + L", CUANTO " + numero(bl.cuanto)});
        if (bl.id != 0 && bl.id == nuevo) { rectNuevo = r; }
        if (!listo) {
            const Pendiente pe{(x[k + s] + x[k + s + 1]) / 2, nombre + L" " + numero(bl.tamano)};
            const bool primero = bl.id != 0 && (bl.id == nuevo || bl.id == atendido);
            pendientes.insert(primero ? pendientes.begin() : pendientes.end(), pe);
        }
    }
    for (const Pendiente& p : pendientes) {
        const int largo = anchoTexto(hdc, p.texto, letra);
        const int inicio = std::max<int>(area.left, std::min<int>(p.cx - largo / 2, area.right - largo));
        bool libre = true;
        for (const auto& o : ocupados) { libre = libre && (inicio - 6 >= o.second || o.first >= inicio + largo + 6); }
        if (libre) {
            ocupados.push_back({inicio, inicio + largo});
            rellenar(hdc, RECT{p.cx, area.bottom, p.cx + g.t(1.5), escalaY - letra * 3 / 5}, NEGRO);
            escribir(hdc, p.texto, inicio, escalaY, letra, NEGRO);
        }
    }
    return rectNuevo;
}

static void pintarEntrada(HDC hdc, const Lienzo& g, const Estado& e) {
    const RECT entra = g.r(385, 343, 597, 410), listo = g.r(613, 343, 827, 410);
    escribir(hdc, L"ENTRA PROCESO", g.x(385), g.y(327), g.t(25), ROJO);
    caja(hdc, entra, BLANCO, g.t(3));
    if (e.hayCiclo && e.ciclo.entro) { dosLineas(hdc, g, entra, e.ciclo.entra, NEGRO); }
    escribir(hdc, L"LISTO/ENTRAR", g.x(620), g.y(327), g.t(25), ROJO);
    caja(hdc, listo, FONDO, g.t(3));
    if (e.hayCiclo && e.hayListo) { dosLineas(hdc, g, listo, e.listo, GRIS_TEXTO); }
    if (e.hayCiclo && e.ciclo.espera) { escribir(hdc, L"EN ESPERA..", g.x(833), g.y(376), g.t(25), VERDE_TEXTO); }
}

static void flechaEntrada(HDC hdc, const Lienzo& g, const RECT& bloque) {
    const int grosor = std::max(3, g.t(7)), mitad = grosor / 2, ala = g.t(10.5), punta = g.y(430), base = punta - g.t(12);
    const int izquierda = g.x(397), derecha = g.x(606);
    int x = (bloque.left + bloque.right) / 2, arriba = g.y(411);
    if (bloque.right > izquierda && bloque.left < derecha) {
        const int minimo = std::max<int>(bloque.left + ala, izquierda), maximo = std::min<int>(bloque.right - ala, derecha);
        x = minimo <= maximo ? std::clamp(x, minimo, maximo) : std::clamp(x, izquierda, derecha);
        if (x > g.x(599)) { arriba = g.y(392); }
    } else {
        const int origen = g.x(491), desde = std::min(origen, x) - mitad, hasta = std::max(origen, x) - mitad + grosor;
        rellenar(hdc, RECT{desde, arriba, hasta, arriba + grosor}, NEGRO);
    }
    rellenar(hdc, RECT{x - mitad, arriba, x - mitad + grosor, base + 1}, NEGRO);
    triangulo(hdc, POINT{x - ala, base}, POINT{x + ala, base}, POINT{x, punta}, NEGRO);
}

static RECT zonaLista{0, 0, 0, 0}, barraLista{0, 0, 0, 0}, pulgarLista{0, 0, 0, 0};
static int filaLista = 0, filasLista = 0, visiblesLista = 0;

static void pintarLista(HDC hdc, const Lienzo& g, const Estado& e) {
    zonaLista = barraLista = pulgarLista = RECT{0, 0, 0, 0};
    filasLista = visiblesLista = 0;
    const RECT atendiendo = g.r(390, 607, 600, 670);
    escribir(hdc, L"ATENDIENDO PROCESO", g.x(390), g.y(593), g.t(21.5), ROJO);
    caja(hdc, atendiendo, BLANCO, g.t(3));
    if (e.hayCiclo && e.ciclo.atendio) { dosLineas(hdc, g, atendiendo, e.ciclo.atendido, NEGRO); }
    escribir(hdc, L"LISTA RR", g.x(625), g.y(589), g.t(25.5), ROJO);
    caja(hdc, g.r(625, 605, 1525, 668), FONDO, g.t(4));
    if (!e.hayCiclo || e.ciclo.lista.empty()) { return; }

    const std::vector<Proceso>& lista = e.ciclo.lista;
    const int n = static_cast<int>(lista.size());
    int id = 0, cuanto = 0;
    for (const Proceso& p : lista) { id = std::max(id, p.id); cuanto = std::max(cuanto, p.cuanto); }
    const RECT area = g.r(650, 610, 1506, 663);
    const int ancho = area.right - area.left, alto = area.bottom - area.top, cy = (area.top + area.bottom) / 2;
    const int sep = g.t(10), tarjeta = (ancho - sep * (n - 1)) / n, cabe = tarjeta - g.t(8) - 4;
    int letra = std::min(g.t(19), static_cast<int>((alto - 4) / 1.1));
    const std::wstring largo = L"P" + numero(id) + L"  CUANTO " + numero(cuanto);
    if (cabe > 0) { letra = std::min(letra, altoQueCabe(hdc, largo, cabe, g.t(19))); }
    if (cabe > 0 && letra >= LEGIBLE + 1) {
        for (int i = 0; i < n; ++i) {
            const int x = area.left + i * (tarjeta + sep);
            const std::wstring texto = L"P" + numero(lista[i].id) + L"  CUANTO " + numero(lista[i].cuanto);
            celda(hdc, g, RECT{x, area.top, x + tarjeta, area.bottom}, texto, letra);
        }
        flechaLado(hdc, g, g.x(641), g.x(607), cy);
        return;
    }

    escribir(hdc, L"PROCESO:CUANTO", g.x(760), g.y(591), g.t(17), ROJO);
    caja(hdc, area, BLANCO, std::max(2, g.t(2.5)));
    const std::wstring corto = L"P" + numero(id) + L":" + numero(cuanto);
    int columnas = 1, filas = 1, util = ancho - 8;
    const auto medir = [&](int espacio) {
        const int hueco = letra >= LEGIBLE ? std::max(6, g.t(7)) : std::max(3, letra / 2);
        columnas = std::max(1, espacio / (anchoTexto(hdc, corto, letra, false) + hueco));
        filas = std::max(1, static_cast<int>((alto - 6) / (letra * 1.15)));
    };
    for (letra = g.t(17);; --letra) {
        medir(util);
        if (columnas * filas >= n || letra <= LETRA_LISTA) { break; }
    }
    const bool rueda = columnas * filas < n;
    if (rueda) { util -= g.t(14); medir(util); }
    filasLista = (n + columnas - 1) / columnas;
    visiblesLista = filas;
    filaLista = std::clamp(filaLista, 0, std::max(0, filasLista - filas));
    zonaLista = area;
    const int anchoCelda = util / columnas, altoCelda = (alto - 6) / filas, primero = filaLista * columnas;
    for (int i = primero; i < std::min(n, primero + columnas * filas); ++i) {
        const int x = area.left + 4 + ((i - primero) % columnas) * anchoCelda, y = area.top + 3 + ((i - primero) / columnas) * altoCelda;
        escribir(hdc, L"P" + numero(lista[i].id) + L":" + numero(lista[i].cuanto), x + anchoCelda / 2, y + altoCelda / 2, letra, NEGRO, CENTRO, false);
    }
    if (rueda) {
        barraLista = RECT{area.right - g.t(14) - 3, area.top + 3, area.right - 3, area.bottom - 3};
        rellenar(hdc, barraLista, LUZ);
        const int largo = barraLista.bottom - barraLista.top, altoPulgar = std::max(g.t(10), largo * filas / filasLista);
        const int arriba = barraLista.top + (largo - altoPulgar) * filaLista / std::max(1, filasLista - filas);
        pulgarLista = RECT{barraLista.left + 2, arriba, barraLista.right - 2, arriba + altoPulgar};
        rellenar(hdc, pulgarLista, SOMBRA);
    }
    if (filaLista == 0) { flechaLado(hdc, g, g.x(641), g.x(607), area.top + 3 + altoCelda / 2); }
}

bool rodarLista(POINT p, int pasos) {
    if (!dentro(zonaLista, p) || filasLista <= visiblesLista) { return false; }
    const int antes = filaLista;
    filaLista = std::clamp(filaLista - pasos, 0, filasLista - visiblesLista);
    return filaLista != antes;
}

bool clicLista(POINT p) {
    if (!dentro(barraLista, p)) { return false; }
    if (p.y < pulgarLista.top) { rodarLista(p, visiblesLista); } else if (p.y > pulgarLista.bottom) { rodarLista(p, -visiblesLista); }
    return true;
}

static int piezasCondensadas(const Ciclo& c, std::vector<int>& piezas) {
    const std::vector<Bloque> antes = leerBloques(c.memoriaDescarga), despues = leerBloques(c.memoriaFinal);
    std::size_t i = 0;
    int posAntes = 0, posDespues = 0;
    for (const Bloque& d : despues) {
        posDespues += d.tamano;
        std::vector<int> tramos;
        bool huecos = true;
        for (; i < antes.size() && posAntes < posDespues; ++i) {
            tramos.push_back(antes[i].tamano);
            huecos = huecos && antes[i].id == 0;
            posAntes += antes[i].tamano;
        }
        if (d.id == 0 && huecos && tramos.size() > 1) { piezas = tramos; return d.tamano; }
    }
    return 0;
}

static void pintarDescarga(HDC hdc, const Lienzo& g, const Estado& e) {
    const bool descargo = e.hayCiclo && e.ciclo.descargo;
    const RECT descarga = g.r(395, 713, 567, 768);
    escribir(hdc, L"DESCARGANDO PROCESO", g.x(393), g.y(700), g.t(17), ROJO);
    caja(hdc, descarga, descargo ? ROSA : FONDO, g.t(3));
    if (descargo) { dosLineas(hdc, g, descarga, Proceso{e.ciclo.atendido.id, e.ciclo.atendido.tamano, 0}, ROSA_TEXTO); }
    escribir(hdc, L"CONDENSANDO HUECOS", g.x(623), g.y(701), g.t(17), ROJO);
    caja(hdc, g.r(617, 712, 1080, 770), FONDO, g.t(3));
    caja(hdc, g.r(1132, 710, 1502, 768), FONDO, g.t(3));
    std::vector<int> piezas;
    const int unido = e.hayCiclo && e.ciclo.condenso ? piezasCondensadas(e.ciclo, piezas) : 0;
    if (unido == 0) { return; }

    const RECT area = g.r(646, 722, 1062, 760);
    const int n = static_cast<int>(piezas.size()), sep = g.t(n <= 4 ? 10 : 5);
    const int ancho = (area.right - area.left - sep * (n - 1)) / n, util = ancho - g.t(8) - 4;
    int letra = g.t(22), sinKB = g.t(22);
    for (int pieza : piezas) {
        letra = std::min(letra, altoQueCabe(hdc, numero(pieza) + L" KB", util, g.t(22)));
        sinKB = std::min(sinKB, altoQueCabe(hdc, numero(pieza), util, g.t(22)));
    }
    const bool conKB = letra >= LEGIBLE;
    for (int i = 0; i < n; ++i) {
        const int x = area.left + i * (ancho + sep);
        const std::wstring texto = numero(piezas[i]) + (conKB ? L" KB" : L"");
        celda(hdc, g, RECT{x, area.top, x + ancho, area.bottom}, texto, conKB ? letra : sinKB);
    }
    flechaLado(hdc, g, g.x(1091), g.x(1125), g.y(741));
    celda(hdc, g, g.r(1150, 722, 1482, 760), numero(unido) + L" KB", g.t(22));
}

static const Zona* zonaEn(POINT p) { for (const Zona& z : zonas) { if (dentro(z.r, p)) { return &z; } } return nullptr; }

bool sobreBloque(POINT p) { return zonaEn(p) != nullptr; }

static void pintarAviso(HDC hdc, const RECT& cliente, const Lienzo& g, const std::wstring& texto, POINT raton) {
    const int letra = std::max(12, g.t(16)), ancho = anchoTexto(hdc, texto, letra, false) + 14, alto = letra + 12;
    const int x = std::max<int>(2, std::min<int>(raton.x + 14, cliente.right - 2 - ancho));
    const int y = raton.y - alto - 10 < 2 ? raton.y + 22 : raton.y - alto - 10;
    rellenar(hdc, RECT{x, y, x + ancho, y + alto}, AVISO);
    contorno(hdc, RECT{x, y, x + ancho, y + alto}, 1, NEGRO);
    escribir(hdc, texto, x + 7, y + alto / 2, letra, NEGRO, IZQUIERDA, false);
}

void pintarPrincipal(HDC hdc, const RECT& cliente, const Estado& e, POINT raton) {
    zonas.clear();
    rellenar(hdc, cliente, FONDO);
    const Lienzo g = escalaPrincipal(cliente);
    bisel(hdc, g.r(362, 104, 1554, 937), g.t(3), OSCURO, BLANCO);
    for (double y : {300, 565, 795}) { rellenar(hdc, g.r(365, y, 1551, y + 4), NEGRO); }
    pintarConfiguracion(hdc, g, e);

    std::map<int, int> reales;
    int nuevo = 0, atendido = 0;
    std::string arriba = e.memoriaMB > 0 ? "[0," + std::to_string(e.memoriaMB * 1024) + ",0]" : "", abajo;
    if (e.hayCiclo) {
        for (const Proceso& p : e.ciclo.lista) { reales[p.id] = p.tamano; }
        if (e.ciclo.atendio) { atendido = e.ciclo.atendido.id; reales[atendido] = e.ciclo.atendido.tamano; }
        if (e.ciclo.entro) { nuevo = e.ciclo.entra.id; reales[nuevo] = e.ciclo.entra.tamano; }
        arriba = e.ciclo.memoriaInicial;
        abajo = e.ciclo.memoriaFinal;
    }
    const bool buddy = e.hayCiclo && e.buddy;

    pintarEntrada(hdc, g, e);
    const RECT rectNuevo = barra(hdc, g, ARRIBA, arriba, buddy, nuevo, atendido, reales);
    if (rectNuevo.right > rectNuevo.left) { flechaEntrada(hdc, g, rectNuevo); }
    pintarLista(hdc, g, e);
    pintarDescarga(hdc, g, e);
    escribir(hdc, L"MEMORIA AL INICIAR CICLO", g.x(1548), g.y(398), g.t(20.5), ROJO, DERECHA);
    escribir(hdc, L"MEMORIA AL TERMINAR CICLO", g.x(370), g.y(814), g.t(20.5), ROJO);
    barra(hdc, g, ABAJO, abajo, buddy, 0, 0, reales);
    boton(hdc, g, TERMINAR, L"TERMINAR", 29.5, e.presionado == TERMINAR, e.corriendo ? BOTON_ROJO : FONDO, e.corriendo ? RGB(140, 22, 28) : APAGADO, 4, L"(S)");
    const Zona* z = zonaEn(raton);
    if (z != nullptr) { pintarAviso(hdc, cliente, g, z->texto, raton); }
}

static const double MARGEN = 14, RENGLON = 29, ALTO_CAJA = 42;

static int letraLateral(HDC hdc, const Lienzo& g) {
    return altoQueCabe(hdc, L"MEMORIA (PROMEDIO):", g.x(ANCHO_LATERAL - MARGEN) - g.x(MARGEN), g.t(23));
}

static void renglones(HDC hdc, const Lienzo& g, double y, const std::vector<std::wstring>& textos, int letra, COLORREF color) {
    for (const std::wstring& texto : textos) { escribir(hdc, texto, g.x(MARGEN), g.y(y), letra, color); y += RENGLON; }
}

static void campoValor(HDC hdc, const Lienzo& g, double y0, const std::wstring& texto) {
    const RECT c = g.r(MARGEN, y0, 150, y0 + ALTO_CAJA);
    caja(hdc, c, BLANCO, g.t(2));
    escribir(hdc, texto, c.left + g.t(8), (c.top + c.bottom) / 2, altoQueCabe(hdc, texto, c.right - c.left - g.t(14), g.t(28)), CAFE);
}

void pintarIndicadores(HDC hdc, const RECT& cliente, const Estado& e) {
    rellenar(hdc, cliente, FONDO);
    const Lienzo g = escalaIndicadores(cliente);
    const int letra = letraLateral(hdc, g);
    renglones(hdc, g, 46, {L"PRINCIPALES", L"INDICADORES:"}, letra, ROJO);
    renglones(hdc, g, 136, {L"PROCESOS ATENDIDOS:"}, letra, CAFE);
    renglones(hdc, g, 258, {L"MEMORIA OCUPADA:"}, letra, CAFE);
    const std::vector<Bloque> b = leerBloques(e.ciclo.memoriaInicial);
    const int ocupada = static_cast<int>(std::lround(100.0 * tamanoOcupado(b) / std::max(1, tamanoTotal(b))));
    campoValor(hdc, g, 158, e.hayCiclo ? numero(e.atendidos) : L"");
    campoValor(hdc, g, 280, e.hayCiclo ? numero(ocupada) + L"%" : L"");
}

void pintarEstadisticas(HDC hdc, const RECT& cliente, const Estado& e) {
    rellenar(hdc, cliente, FONDO);
    const Lienzo g = escalaEstadisticas(cliente);
    const int letra = letraLateral(hdc, g);
    renglones(hdc, g, 50, {L"ESTADISTICAS:"}, letra, ROJO);
    renglones(hdc, g, 108, {L"NUMERO TOTAL DE", L"PROCESOS ATENDIDOS", L"(TERMINADOS):"}, letra, CAFE);
    renglones(hdc, g, 296, {L"PORCENTAJE DE", L"OCUPACION DE", L"MEMORIA (PROMEDIO):"}, letra, CAFE);
    campoValor(hdc, g, 188, e.hayEstadisticas ? numero(e.atendidos) : L"");
    campoValor(hdc, g, 376, e.hayEstadisticas ? numero(static_cast<int>(std::lround(e.ocupacion))) + L"%" : L"");
}
