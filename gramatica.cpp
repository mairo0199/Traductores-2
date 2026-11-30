#include "gramatica.h"

#include <cctype>
#include <cstdlib>
#include <fstream>

GramaticaLR::GramaticaLR(): numReglas(0), filas(0), columnas(0){}

bool GramaticaLR::cargar(const string &archivoLR){
    ifstream f(archivoLR.c_str());
    if (!f) return false;

    f >> numReglas;
    if (!f || numReglas <= 0) return false;

    idRegla.resize(numReglas);
    lonRegla.resize(numReglas);
    nombreRegla.resize(numReglas);
    textoRegla.assign(numReglas, "");

    for (int i= 0; i < numReglas; i++)
        f >> idRegla[i] >> lonRegla[i] >> nombreRegla[i];

    f >> filas >> columnas;
    if (!f || filas <= 0 || columnas <= 0) return false;

    tabla.resize(filas * columnas);
    for (int i= 0; i < filas * columnas; i++)
        f >> tabla[i];

    return !f.fail();
}

void GramaticaLR::cargarTextoReglas(const string &archivoINF){
    ifstream f(archivoINF.c_str());
    string linea;
    while (getline(f, linea)){
        if (linea.size() < 2 || linea[0] != 'R' || !isdigit((unsigned char)linea[1])) continue;
        size_t esp= linea.find(' ');
        if (esp == string::npos) continue;
        int n= atoi(linea.substr(1, esp - 1).c_str());
        if (n >= 1 && n <= numReglas){
            string texto= linea.substr(esp + 1);
            while (!texto.empty() && (texto[texto.size()-1] == ' ' || texto[texto.size()-1] == '\r'))
                texto.erase(texto.size() - 1);
            textoRegla[n - 1]= texto;
        }
    }
}

int GramaticaLR::accion(int fila, int columna){
    if (fila < 0 || fila >= filas || columna < 0 || columna >= columnas) return 0;
    return tabla[fila * columnas + columna];
}
