#ifndef _TABLASIMBOLOS
#define _TABLASIMBOLOS

#include <list>
#include <string>

using namespace std;

const int TAM= 211;

class ElementoTabla{
public:
    string simbolo;
    char tipo;
    int linea;

    virtual ~ElementoTabla(){}
    virtual bool esVariable(){ return false; }
    virtual bool esVarLocal(){ return false; }
    virtual bool esFuncion(){ return false; }
    virtual void muestra(){}
};

class Variable: public ElementoTabla{
protected:
    bool local;
public:
    string ambito;      // "" = global; si no, la función a la que pertenece

    Variable(char tipo, const string &simbolo, const string &ambito, int linea){
        this->tipo= tipo;
        this->simbolo= simbolo;
        this->ambito= ambito;
        this->linea= linea;
        local= !ambito.empty();
    }
    bool esVarLocal(){ return local; }
    bool esVariable(){ return true; }
    void muestra();
};

class Funcion: public ElementoTabla{
public:
    string parametros;  // tipo de cada parámetro, ej. "if" = (int, float)

    Funcion(char tipo, const string &simbolo, const string &parametros, int linea){
        this->tipo= tipo;
        this->simbolo= simbolo;
        this->parametros= parametros;
        this->linea= linea;
    }
    bool esFuncion(){ return true; }
    void muestra();
};

class DefVar;
class DefFunc;
class Parametro;

class TablaSimbolos{
protected:
    list <ElementoTabla*> tabla[TAM];
    int dispersion(const string &simbolo);
public:
    list <string> *listaErrores;

    TablaSimbolos(list <string> *listaErrores);
    ~TablaSimbolos();

    void agrega(ElementoTabla *elemento);
    void muestra();

    bool varGlobalDefinida(const string &simbolo);
    bool funcionDefinida(const string &simbolo);
    bool varLocalDefinida(const string &variable, const string &funcion);

    Funcion*  buscaFuncion(const string &simbolo);
    Variable* buscaVariable(const string &simbolo, const string &ambito);  // local primero, luego global

    void agrega(DefVar *defVar);
    void agrega(DefFunc *defFunc);
    void agrega(Parametro *parametros);

    void error(int linea, const string &mensaje);
};

#endif
