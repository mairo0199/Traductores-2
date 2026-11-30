#include "tablaSimbolos.h"
#include "arbol.h"

#include <iomanip>
#include <iostream>
#include <sstream>

void Variable::muestra(){
    cout << left << setw(10) << "Variable" << setw(14) << simbolo << setw(8) << Nodo::nombreTipo(tipo)
         << (local ? "local de " + ambito : "global") << endl;
}

void Funcion::muestra(){
    string params;
    for (size_t i= 0; i < parametros.size(); i++)
        params+= (i ? ", " : "") + Nodo::nombreTipo(parametros[i]);
    cout << left << setw(10) << "Funcion" << setw(14) << simbolo << setw(8) << Nodo::nombreTipo(tipo)
         << "parametros (" << params << ")" << endl;
}

// ---------------------------------------------------------------------------
TablaSimbolos::TablaSimbolos(list <string> *listaErrores): listaErrores(listaErrores){}

TablaSimbolos::~TablaSimbolos(){
    for (int i= 0; i < TAM; i++)
        for (list<ElementoTabla*>::iterator it= tabla[i].begin(); it != tabla[i].end(); it++)
            delete *it;
}

void TablaSimbolos::error(int linea, const string &mensaje){
    stringstream ss;
    ss << "Linea " << linea << ": " << mensaje;
    listaErrores->push_back(ss.str());
}

int TablaSimbolos::dispersion(const string &simbolo){
    unsigned int h= 0;
    for (size_t i= 0; i < simbolo.length(); i++){
        h+= 4 * (unsigned char)simbolo[i];
        h%= TAM;
    }
    return h % TAM;
}

void TablaSimbolos::agrega(ElementoTabla *elemento){
    tabla[dispersion(elemento->simbolo)].push_back(elemento);
}

void TablaSimbolos::muestra(){
    cout << left << setw(7) << "Lista" << setw(10) << "Clase" << setw(14) << "Simbolo"
         << setw(8) << "Tipo" << "Ambito / Parametros" << endl;
    cout << string(66, '-') << endl;

    bool vacia= true;
    for (int i= 0; i < TAM; i++)
        for (list<ElementoTabla*>::iterator it= tabla[i].begin(); it != tabla[i].end(); it++){
            cout << left << setw(7) << i;
            (*it)->muestra();
            vacia= false;
        }
    if (vacia) cout << "(vacia)" << endl;
}

// ---------------------------------------------------------------------------
// Búsquedas
// ---------------------------------------------------------------------------
bool TablaSimbolos::funcionDefinida(const string &funcion){
    return buscaFuncion(funcion) != NULL;
}

bool TablaSimbolos::varGlobalDefinida(const string &variable){
    list<ElementoTabla*> &l= tabla[dispersion(variable)];
    for (list<ElementoTabla*>::iterator it= l.begin(); it != l.end(); it++)
        if ((*it)->esVariable() && !(*it)->esVarLocal() && (*it)->simbolo == variable) return true;
    return false;
}

bool TablaSimbolos::varLocalDefinida(const string &variable, const string &funcion){
    list<ElementoTabla*> &l= tabla[dispersion(variable)];
    for (list<ElementoTabla*>::iterator it= l.begin(); it != l.end(); it++)
        if ((*it)->esVariable() && (*it)->esVarLocal() && (*it)->simbolo == variable &&
            ((Variable*)*it)->ambito == funcion) return true;
    return false;
}

Funcion* TablaSimbolos::buscaFuncion(const string &simbolo){
    list<ElementoTabla*> &l= tabla[dispersion(simbolo)];
    for (list<ElementoTabla*>::iterator it= l.begin(); it != l.end(); it++)
        if ((*it)->esFuncion() && (*it)->simbolo == simbolo) return (Funcion*)*it;
    return NULL;
}

Variable* TablaSimbolos::buscaVariable(const string &simbolo, const string &ambito){
    Variable *global= NULL;
    list<ElementoTabla*> &l= tabla[dispersion(simbolo)];
    for (list<ElementoTabla*>::iterator it= l.begin(); it != l.end(); it++){
        if (!(*it)->esVariable() || (*it)->simbolo != simbolo) continue;
        Variable *v= (Variable*)*it;
        if (v->esVarLocal()){
            if (!ambito.empty() && v->ambito == ambito) return v;
        }
        else global= v;
    }
    return global;
}

// ---------------------------------------------------------------------------
// Registro de definiciones (los tres métodos de la práctica del Módulo 5)
// ---------------------------------------------------------------------------
void TablaSimbolos::agrega(DefVar *defVar){
    char tipo= Nodo::tipoDe(defVar->tipo);
    const string &ambito= Nodo::ambito;

    for (Nodo *p= defVar->listaVar; p != NULL; p= p->sig){
        const string &nombre= p->simbolo;

        if (tipo == 'v'){
            error(p->linea, "la variable \"" + nombre + "\" no puede ser de tipo void");
        }
        else if (ambito.empty()){
            if (varGlobalDefinida(nombre))
                error(p->linea, "variable global \"" + nombre + "\" redefinida");
            else if (funcionDefinida(nombre))
                error(p->linea, "\"" + nombre + "\" ya esta definido como funcion");
            else
                agrega(new Variable(tipo, nombre, "", p->linea));
        }
        else{
            if (varLocalDefinida(nombre, ambito))
                error(p->linea, "variable local \"" + nombre + "\" redefinida (en la funcion " + ambito + ")");
            else
                agrega(new Variable(tipo, nombre, ambito, p->linea));
        }
    }
}

void TablaSimbolos::agrega(Parametro *parametros){
    const string &ambito= Nodo::ambito;

    for (Nodo *p= parametros; p != NULL; p= p->sig){
        Parametro *par= (Parametro*)p;
        char tipo= Nodo::tipoDe(par->tipo);

        if (tipo == 'v')
            error(par->linea, "el parametro \"" + par->simbolo + "\" no puede ser de tipo void");
        else if (varLocalDefinida(par->simbolo, ambito))
            error(par->linea, "parametro \"" + par->simbolo + "\" repetido (en la funcion " + ambito + ")");
        else
            agrega(new Variable(tipo, par->simbolo, ambito, par->linea));
    }
}

void TablaSimbolos::agrega(DefFunc *defFunc){
    const string &nombre= defFunc->simbolo;

    if (nombre == "imprime")
        error(defFunc->linea, "imprime es una funcion predefinida y no se puede redefinir");
    else if (funcionDefinida(nombre))
        error(defFunc->linea, "funcion \"" + nombre + "\" redefinida");
    else if (varGlobalDefinida(nombre))
        error(defFunc->linea, "\"" + nombre + "\" ya esta definido como variable global");
    else{
        string tipos= defFunc->parametros ? defFunc->parametros->cadTipos() : "";
        agrega(new Funcion(Nodo::tipoDe(defFunc->tipo), nombre, tipos, defFunc->linea));
    }
}
