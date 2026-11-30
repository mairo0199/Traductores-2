#ifndef _SINTACTICO
#define _SINTACTICO

#include <string>
#include <vector>

#include "arbol.h"
#include "gramatica.h"
#include "pila.h"

using namespace std;

/*
  Analizador sintáctico LR(1) que construye el árbol sintáctico.

  En cada reducción se sacan de la pila los 2*n elementos de la regla
  (n símbolos con su estado) y con ellos se crea el nodo del árbol
  (construyeNodo). El nodo se guarda en el NoTerminal que se mete a la pila.
*/
class Sintactico{
private:
    GramaticaLR &gramatica;
    Nodo* construyeNodo(int regla, vector<ElementoPila*> &rhs);

public:
    bool mostrarTraza;
    string mensajeError;

    Sintactico(GramaticaLR &g);
    Nodo* analiza(const string &fuente, bool &ok);   // devuelve el árbol (NULL si el programa está vacío)
};

#endif
