#include "pila.h"
#include <sstream>

static string aTexto(int n){
    stringstream ss;
    ss << n;
    return ss.str();
}

Estado::Estado(int id): ElementoPila(id, aTexto(id)){}

Pila::~Pila(){
    while (!lista.empty()) delete pop();
}

void Pila::push(ElementoPila *x){
    lista.push_front(x);
}

ElementoPila* Pila::pop(){
    if (lista.empty()) return NULL;
    ElementoPila *x= lista.front();
    lista.pop_front();
    return x;
}

ElementoPila* Pila::top(){
    return lista.empty() ? NULL : lista.front();
}

string Pila::aCadena(){
    string s;
    for (list<ElementoPila*>::reverse_iterator it= lista.rbegin(); it != lista.rend(); it++){
        s+= (*it)->simbolo;
        if ((*it)->esEstado()) s+= " ";
    }
    return s;
}
