#pragma once
#include <string>
#include <vector>
struct Bloque { int id, tamano, cuanto; };
std::vector<Bloque> leerBloques(const std::string& texto);
int tamanoTotal(const std::vector<Bloque>& bloques);
int tamanoOcupado(const std::vector<Bloque>& bloques);
