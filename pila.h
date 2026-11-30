#ifndef _PILA
#define _PILA

#include <list>
#include <string>

using namespace std;

class Nodo;

// Elemento de la pila LR. Los NoTerminal llevan en 'nodo' el subárbol construido.
class ElementoPila{
public:
    int id;           // Terminal/NoTerminal: columna en la tabla.  Estado: número de estado
    string simbolo;
    int linea;        // línea del código fuente (terminales)
    Nodo *nodo;

    ElementoPila(int id, const string &simbolo, int linea= 0): id(id), simbolo(simbolo), linea(linea), nodo(NULL){}
    virtual ~ElementoPila(){}
    virtual bool esEstado(){ return false; }
};

class Estado: public ElementoPila{
public:
    Estado(int id);
    bool esEstado(){ return true; }
};

class Terminal: public ElementoPila{
public:
    Terminal(int id, const string &simbolo, int linea): ElementoPila(id, simbolo, linea){}
};

class NoTerminal: public ElementoPila{
public:
    NoTerminal(int id, const string &simbolo): ElementoPila(id, simbolo){}
};

// La pila es dueña de sus elementos, pero no de los nodos del árbol.
class Pila{
private:
    list <ElementoPila*> lista;
public:
    ~Pila();
    void push(ElementoPila *x);
    ElementoPila* top();
    ElementoPila* pop();      // quien lo saca debe liberarlo
    string aCadena();
};

#endif
