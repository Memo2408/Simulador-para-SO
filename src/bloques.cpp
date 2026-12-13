#include "bloques.h"

#include <cstdio>

std::vector<Bloque> leerBloques(const std::string& texto) {
    std::vector<Bloque> bloques;
    for (std::size_t pos = texto.find('['); pos != std::string::npos; pos = texto.find('[', pos + 1)) {
        Bloque b{0, 0, 0};
        if (std::sscanf(texto.c_str() + pos, "[%d,%d,%d]", &b.id, &b.tamano, &b.cuanto) == 3) { bloques.push_back(b); }
    }
    return bloques;
}

int tamanoTotal(const std::vector<Bloque>& bloques) {
    int total = 0;
    for (const Bloque& b : bloques) { total += b.tamano; }
    return total;
}

int tamanoOcupado(const std::vector<Bloque>& bloques) {
    int ocupado = 0;
    for (const Bloque& b : bloques) { ocupado += b.id != 0 ? b.tamano : 0; }
    return ocupado;
}
