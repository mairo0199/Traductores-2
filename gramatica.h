#ifndef _GRAMATICA
#define _GRAMATICA

#include <string>
#include <vector>

using namespace std;

/*
  Gramática LR(1) cargada desde un archivo .lr (formato de DescripcionArchivosGramaticas.pdf):
    <numReglas>
    <idRegla> <lonRegla> <nombre>        (una línea por regla)
    <filas> <columnas>
    <tabla: filas x columnas enteros>
  Tabla:  0 = error,  n>0 = desplazamiento/transición,  -1 = aceptación,  -n = reducción R(n-1)
*/
class GramaticaLR{
public:
    int numReglas;
    vector<int>    idRegla;
    vector<int>    lonRegla;
    vector<string> nombreRegla;
    vector<string> textoRegla;     // desde el .inf (opcional, solo para mostrar)

    int filas, columnas;
    vector<int> tabla;

    GramaticaLR();
    bool cargar(const string &archivoLR);
    void cargarTextoReglas(const string &archivoINF);
    int  accion(int fila, int columna);
};

#endif
