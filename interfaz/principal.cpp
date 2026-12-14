#include "pintura.h"

#include <dwmapi.h>
#include <windowsx.h>

#include <memory>

#include "vistas.h"
#include "../src/buddy.h"
#include "../src/primer_ajuste.h"

static const wchar_t* const TITULO = L"Simulador de memoria y procesos";
static const UINT_PTR RELOJ = 1;
static const UINT PAUSAS[4] = {0, 3000, 1200, 400};
static const double ANCHO = 1196, ALTO = 850, ANCHO_LATERAL = 328, ALTO_INDICADORES = 234, ALTO_ESTADISTICAS = 286;

static Estado estado;
static HWND principal = nullptr, indicadores = nullptr, estadisticas = nullptr, campos[3] = {};
static POINT raton{-1, -1};
static std::unique_ptr<Memoria> memoria;
static std::unique_ptr<Generador> generador;
static std::unique_ptr<Simulador> simulador;

static void repintar() { for (HWND v : {principal, indicadores, estadisticas}) { if (v != nullptr) { InvalidateRect(v, nullptr, FALSE); } } }

static void titular() {
    std::wstring titulo = TITULO;
    if (estado.hayCiclo) {
        titulo += (estado.buddy ? L" - Buddy System - Ciclo " : L" - Primer Ajuste - Ciclo ") + std::to_wstring(estado.ciclo.numero);
        if (estado.terminado) { titulo += L" - Simulación terminada"; }
    }
    SetWindowTextW(principal, titulo.c_str());
}

static void reloj() {
    if (estado.corriendo) { SetTimer(principal, RELOJ, PAUSAS[estado.velocidad], nullptr); } else { KillTimer(principal, RELOJ); }
}

static RECT visible(HWND h) {
    RECT r;
    if (FAILED(DwmGetWindowAttribute(h, DWMWA_EXTENDED_FRAME_BOUNDS, &r, sizeof(r)))) { GetWindowRect(h, &r); }
    return r;
}

static void colocar(HWND ventana, int derecha, int borde, bool porArriba) {
    RECT r; GetWindowRect(ventana, &r);
    const RECT v = visible(ventana);
    const int x = std::max<int>(GetSystemMetrics(SM_XVIRTUALSCREEN), derecha - v.right + r.left);
    SetWindowPos(ventana, nullptr, x, (porArriba ? borde - v.top : borde - v.bottom) + r.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
}

static void alinearLaterales() {
    if (estadisticas == nullptr || IsIconic(principal) || !IsWindowVisible(principal)) { return; }
    const RECT p = visible(principal);
    colocar(estadisticas, p.left, p.top, true);
    colocar(indicadores, p.left, p.bottom, false);
}

static Escala escalaVentana() {
    RECT cliente{0, 0, 0, 0}; GetClientRect(principal, &cliente);
    return escalaPrincipal(cliente);
}

static void acomodarCampos() {
    RECT cliente{0, 0, 0, 0}; GetClientRect(principal, &cliente);
    if (campos[0] == nullptr || cliente.right <= 0 || cliente.bottom <= 0) { return; }
    const Escala g = escalaPrincipal(cliente);
    const HFONT letra = fuente(std::max(8, static_cast<int>((campo(g, 0).bottom - campo(g, 0).top) / 1.2)));
    for (int i = 0; i < 3; ++i) {
        const RECT r = campo(g, i);
        MoveWindow(campos[i], r.left + g.t(2), r.top, r.right - r.left - g.t(4), r.bottom - r.top, TRUE);
        SendMessageW(campos[i], WM_SETFONT, reinterpret_cast<WPARAM>(letra), TRUE);
        SendMessageW(campos[i], EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, 0);
    }
}

static bool leerCampo(int indice, int& valor) {
    wchar_t texto[32]; GetWindowTextW(campos[indice], texto, 32);
    std::wstring limpio;
    for (const wchar_t* c = texto; *c != 0; ++c) { if (*c != L' ') { limpio += *c; } }
    if (limpio.empty() || limpio.size() > 9 || limpio.find_first_not_of(L"0123456789") != std::wstring::npos) { return false; }
    valor = std::stoi(limpio);
    return true;
}

static void avanzar() {
    simulador->ciclo();
    const Proceso* listo = simulador->procesoListo();
    estado.ciclo = simulador->ultimo();
    estado.hayCiclo = true;
    estado.hayListo = listo != nullptr;
    if (listo != nullptr) { estado.listo = *listo; }
    estado.atendidos = simulador->atendidos();
    estado.ocupacion = simulador->ocupacion();
    titular();
    repintar();
}

static void iniciar() {
    if (estado.corriendo) { return; }
    int cuanto = 0, maxTamano = 0, maxCuanto = 0;
    const int memoriaKB = estado.memoriaMB * 1024;
    const bool hayCuanto = leerCampo(0, cuanto) && cuanto >= 1;
    const bool hayTamano = leerCampo(1, maxTamano) && maxTamano >= 1 && (memoriaKB == 0 || maxTamano <= memoriaKB);
    const bool hayMaximo = leerCampo(2, maxCuanto) && maxCuanto >= 1;
    std::wstring faltas;
    if (estado.algoritmo == 0) { faltas += L"\n- Algoritmo de colocación: elija PRIMER AJUSTE o BUDDY SYSTEM."; }
    if (!hayCuanto) { faltas += L"\n- Cuanto asignado a cada proceso: escriba un número entero desde 1."; }
    if (!hayTamano) {
        faltas += L"\n- Tamaño máximo de memoria de proceso: escriba un número entero desde 1";
        faltas += memoriaKB > 0 ? L" hasta " + std::to_wstring(memoriaKB) + L" (KB)." : L", sin pasar del tamaño de la memoria (en KB).";
    }
    if (!hayMaximo) { faltas += L"\n- Tamaño máximo del cuanto de procesamiento: escriba un número entero desde 1."; }
    if (estado.memoriaMB == 0) { faltas += L"\n- Tamaño de la memoria: elija 1MB, 4MB u 8MB."; }
    if (estado.velocidad == 0) { faltas += L"\n- Velocidad de simulación: elija 1, 2 o 3."; }
    if (!faltas.empty()) {
        const std::wstring mensaje = L"La simulación no puede iniciar. Revise lo siguiente:\n" + faltas;
        MessageBoxW(principal, mensaje.c_str(), L"Faltan datos", MB_OK | MB_ICONWARNING);
        if (!hayCuanto || !hayTamano || !hayMaximo) { SetFocus(campos[!hayCuanto ? 0 : !hayTamano ? 1 : 2]); }
        return;
    }
    estado.buddy = estado.algoritmo == 2;
    simulador.reset();
    if (estado.buddy) { memoria = std::make_unique<Buddy>(memoriaKB); } else { memoria = std::make_unique<PrimerAjuste>(memoriaKB); }
    generador = std::make_unique<Generador>(maxTamano, maxCuanto);
    simulador = std::make_unique<Simulador>(*memoria, *generador, cuanto);
    estado.corriendo = true;
    estado.terminado = estado.hayCiclo = estado.hayEstadisticas = false;
    const int valores[3] = {cuanto, maxTamano, maxCuanto};
    for (int i = 0; i < 3; ++i) { SendMessageW(campos[i], EM_SETREADONLY, TRUE, 0); SetWindowTextW(campos[i], std::to_wstring(valores[i]).c_str()); }
    SetFocus(principal);
    avanzar();
    reloj();
}

static void terminar() {
    if (!estado.corriendo) { return; }
    estado.corriendo = false;
    estado.terminado = estado.hayEstadisticas = true;
    reloj();
    for (HWND c : campos) { SendMessageW(c, EM_SETREADONLY, FALSE, 0); }
    titular();
    repintar();
}

static void ponerVelocidad(int velocidad) {
    if (velocidad < 1 || velocidad > 3 || velocidad == estado.velocidad) { return; }
    estado.velocidad = velocidad;
    reloj();
    repintar();
}

static void cambiarDatos() {
    if (estado.corriendo) { return; }
    if (estado.hayCiclo) { estado.hayCiclo = estado.hayListo = false; titular(); }
    repintar();
}

static void pulsar(int boton) {
    if (boton == INICIAR) { iniciar(); }
    else if (boton == TERMINAR) { terminar(); }
    else if (!estado.corriendo && boton != estado.algoritmo) { estado.algoritmo = boton; cambiarDatos(); }
}

static bool activo(int boton) { return boton == TERMINAR ? estado.corriendo : boton != NINGUNO && !estado.corriendo; }

static void moverRaton(POINT p) { if (sobreBloque(raton) || sobreBloque(p)) { InvalidateRect(principal, nullptr, FALSE); } raton = p; }

static void pintarVentana(HWND ventana) {
    PAINTSTRUCT ps; HDC hdc = BeginPaint(ventana, &ps);
    RECT c; GetClientRect(ventana, &c);
    if (c.right > 0 && c.bottom > 0) {
        HDC lienzo = CreateCompatibleDC(hdc);
        HGDIOBJ anterior = SelectObject(lienzo, CreateCompatibleBitmap(hdc, c.right, c.bottom));
        if (ventana == principal) { pintarPrincipal(lienzo, c, estado, raton); }
        else if (ventana == indicadores) { pintarIndicadores(lienzo, c, estado); }
        else { pintarEstadisticas(lienzo, c, estado); }
        BitBlt(hdc, 0, 0, c.right, c.bottom, lienzo, 0, 0, SRCCOPY);
        DeleteObject(SelectObject(lienzo, anterior));
        DeleteDC(lienzo);
    }
    EndPaint(ventana, &ps);
}

static LRESULT CALLBACK ventanaPrincipal(HWND ventana, UINT mensaje, WPARAM wp, LPARAM lp) {
    const POINT p{GET_X_LPARAM(lp), GET_Y_LPARAM(lp)};
    switch (mensaje) {
    case WM_ERASEBKGND: return 1;
    case WM_PAINT: pintarVentana(ventana); return 0;
    case WM_SIZE: acomodarCampos(); alinearLaterales(); InvalidateRect(ventana, nullptr, FALSE); return 0;
    case WM_MOVE: alinearLaterales(); return 0;
    case WM_GETMINMAXINFO: {
        MINMAXINFO* limites = reinterpret_cast<MINMAXINFO*>(lp);
        limites->ptMinTrackSize = POINT{760, 580};
        if (estadisticas != nullptr && indicadores != nullptr) {
            RECT r; GetWindowRect(ventana, &r);
            const RECT e = visible(estadisticas), i = visible(indicadores), v = visible(ventana);
            const LONG alto = (e.bottom - e.top) + (i.bottom - i.top) + (r.bottom - r.top) - (v.bottom - v.top) + 8;
            limites->ptMinTrackSize.y = std::max<LONG>(580, alto);
        }
        return 0;
    }
    case WM_CTLCOLOREDIT:
    case WM_CTLCOLORSTATIC:
        SetTextColor(reinterpret_cast<HDC>(wp), TINTA);
        SetBkColor(reinterpret_cast<HDC>(wp), BLANCO);
        return reinterpret_cast<LRESULT>(GetStockObject(WHITE_BRUSH));
    case WM_COMMAND: if (HIWORD(wp) == EN_CHANGE) { cambiarDatos(); } return 0;
    case WM_TIMER: if (wp == RELOJ && estado.corriendo) { avanzar(); } return 0;
    case WM_LBUTTONDOWN: {
        const Escala g = escalaVentana();
        const int boton = botonEn(g, p), megas = memoriaEn(g, p);
        SetFocus(ventana);
        if (activo(boton)) { estado.presionado = boton; SetCapture(ventana); repintar(); return 0; }
        if (megas != 0 && !estado.corriendo && megas != estado.memoriaMB) { estado.memoriaMB = megas; cambiarDatos(); }
        ponerVelocidad(velocidadEn(g, p));
        return 0;
    }
    case WM_LBUTTONUP:
        if (estado.presionado != NINGUNO) {
            const int boton = estado.presionado;
            estado.presionado = NINGUNO;
            ReleaseCapture();
            repintar();
            if (botonEn(escalaVentana(), p) == boton) { pulsar(boton); }
        }
        return 0;
    case WM_MOUSEMOVE: { moverRaton(p); TRACKMOUSEEVENT seguir{sizeof(seguir), TME_LEAVE, ventana, 0}; TrackMouseEvent(&seguir); return 0; }
    case WM_MOUSELEAVE: moverRaton(POINT{-1, -1}); return 0;
    case WM_CAPTURECHANGED: if (estado.presionado != NINGUNO) { estado.presionado = NINGUNO; repintar(); } return 0;
    case WM_DESTROY: KillTimer(ventana, RELOJ); PostQuitMessage(0); return 0;
    default: return DefWindowProcW(ventana, mensaje, wp, lp);
    }
}

static LRESULT CALLBACK ventanaLateral(HWND ventana, UINT mensaje, WPARAM wp, LPARAM lp) {
    if (mensaje == WM_ERASEBKGND) { return 1; }
    if (mensaje == WM_PAINT) { pintarVentana(ventana); return 0; }
    return mensaje == WM_CLOSE ? 0 : DefWindowProcW(ventana, mensaje, wp, lp);
}

static bool atenderTecla(const MSG& m) {
    const int tecla = static_cast<int>(m.wParam);
    if (m.message != WM_KEYDOWN) { return false; }
    if ((m.lParam & 0x40000000) != 0 && (tecla == 'S' || tecla == VK_RETURN)) { return true; }
    if (estado.corriendo) {
        if (tecla == 'S') { terminar(); return true; }
        if (tecla >= '1' && tecla <= '3') { ponerVelocidad(tecla - '0'); return true; }
        if (tecla >= VK_NUMPAD1 && tecla <= VK_NUMPAD3) { ponerVelocidad(tecla - VK_NUMPAD0); return true; }
        return false;
    }
    int actual = -1;
    for (int i = 0; i < 3; ++i) { if (campos[i] == GetFocus()) { actual = i; } }
    if (tecla == VK_RETURN && actual != -1) { iniciar(); return true; }
    if (tecla != VK_TAB) { return false; }
    const bool atras = GetKeyState(VK_SHIFT) < 0;
    const int siguiente = actual == -1 ? (atras ? 2 : 0) : (actual + (atras ? 2 : 1)) % 3;
    SetFocus(campos[siguiente]);
    SendMessageW(campos[siguiente], EM_SETSEL, 0, -1);
    return true;
}

static int medida(double v, double k, int extra) { return static_cast<int>(std::lround(v * k)) + extra; }

int WINAPI WinMain(HINSTANCE instancia, HINSTANCE, LPSTR, int mostrar) {
    SetProcessDPIAware();
    WNDCLASSEXW clase{};
    clase.cbSize = sizeof(clase);
    clase.hInstance = instancia;
    clase.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    clase.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    const wchar_t* const nombres[3] = {L"SimuladorPrincipal", L"SimuladorIndicadores", L"SimuladorEstadisticas"};
    for (int i = 0; i < 3; ++i) { clase.lpfnWndProc = i == 0 ? ventanaPrincipal : ventanaLateral; clase.lpszClassName = nombres[i]; RegisterClassExW(&clase); }

    const DWORD estilo = (WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX) | WS_CLIPCHILDREN, estiloLateral = WS_OVERLAPPED | WS_CAPTION;
    RECT area, marco{0, 0, 100, 100}, lateral{0, 0, 100, 100};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &area, 0);
    AdjustWindowRectEx(&marco, estilo, FALSE, 0);
    AdjustWindowRectEx(&lateral, estiloLateral, FALSE, 0);
    const int extraAncho = marco.right - marco.left - 100, extraAlto = marco.bottom - marco.top - 100;
    const int extraAnchoL = lateral.right - lateral.left - 100, extraAltoL = lateral.bottom - lateral.top - 100;
    const int anchoLibre = area.right - area.left, altoLibre = area.bottom - area.top;
    const double k = std::clamp(std::min((altoLibre - extraAlto - 8) / ALTO, (anchoLibre - extraAncho - extraAnchoL - 24) / (ANCHO + ANCHO_LATERAL)), 0.55, 1.6);
    const int anchoP = medida(ANCHO, k, extraAncho), altoP = medida(ALTO, k, extraAlto), anchoL = medida(ANCHO_LATERAL, k, extraAnchoL);
    const int altoI = medida(ALTO_INDICADORES, k, extraAltoL), altoE = medida(ALTO_ESTADISTICAS, k, extraAltoL);
    const int x0 = area.left + std::max(0, (anchoLibre - anchoP - anchoL) / 2), y0 = area.top + std::max(0, (altoLibre - altoP) / 2);

    principal = CreateWindowExW(0, nombres[0], TITULO, estilo, x0 + anchoL, y0, anchoP, altoP, nullptr, nullptr, instancia, nullptr);
    if (principal == nullptr) { return 1; }
    for (int i = 0; i < 3; ++i) {
        campos[i] = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_NUMBER | ES_CENTER | ES_AUTOHSCROLL, 0, 0, 10, 10, principal, nullptr, instancia, nullptr);
        SendMessageW(campos[i], EM_SETLIMITTEXT, i == 0 ? 3 : 6, 0);
    }
    acomodarCampos();
    indicadores = CreateWindowExW(0, nombres[1], L"Principales indicadores", estiloLateral, x0, y0 + altoP - altoI, anchoL, altoI, principal, nullptr, instancia, nullptr);
    estadisticas = CreateWindowExW(0, nombres[2], L"Estadísticas", estiloLateral, x0, y0, anchoL, altoE, principal, nullptr, instancia, nullptr);
    ShowWindow(principal, mostrar);
    ShowWindow(estadisticas, SW_SHOWNOACTIVATE);
    ShowWindow(indicadores, SW_SHOWNOACTIVATE);
    alinearLaterales();

    MSG m;
    while (GetMessageW(&m, nullptr, 0, 0) > 0) { if (!atenderTecla(m)) { TranslateMessage(&m); DispatchMessageW(&m); } }
    soltarFuentes();
    return static_cast<int>(m.wParam);
}
