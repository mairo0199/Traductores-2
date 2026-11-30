#ifndef _ARBOL
#define _ARBOL

#include <iostream>
#include <string>

using namespace std;

class TablaSimbolos;

/*
  Árbol sintáctico del lenguaje completo.

  - Las listas (definiciones, sentencias, variables, parámetros, argumentos)
    se encadenan con el campo 'sig'.
  - muestra() y validaTipos() trabajan sobre UN nodo (y sus hijos);
    muestraLista() / validaLista() recorren una lista completa.
  - tipoDato: 'i' int, 'f' float, 's' cadena, 'v' void, 'e' error
    (un nodo con 'e' ya reportó su error; los de arriba no lo repiten).
*/
class Nodo{
public:
    string simbolo;
    Nodo *sig;
    char tipoDato;
    int linea;

    static int sangria;
    static TablaSimbolos *tablaSimbolos;
    static string ambito;           // "" = global; si no, nombre de la función actual

    Nodo(const string &simbolo= "", int linea= 0): simbolo(simbolo), sig(NULL), tipoDato('v'), linea(linea){}
    virtual ~Nodo(){ delete sig; }

    virtual void muestra()= 0;
    virtual void validaTipos(){ tipoDato= 'v'; }

    static void muestraSangria(){ for (int i= 0; i < sangria; i++) cout << "  "; }
    static void etiqueta(const string &texto){ muestraSangria(); cout << texto << endl; }
    static void muestraLista(Nodo *lista){ for (Nodo *p= lista; p != NULL; p= p->sig) p->muestra(); }
    static void validaLista(Nodo *lista){ for (Nodo *p= lista; p != NULL; p= p->sig) p->validaTipos(); }

    static void error(int linea, const string &mensaje);
    static string nombreTipo(char tipo);
    static char tipoDe(const string &palabra);     // "int" -> 'i', ...
};

// ---------------------------------------------------------------------------
// Expresiones
// ---------------------------------------------------------------------------
class Expresion: public Nodo{
public:
    Expresion *izq, *der;
    Expresion(const string &simbolo= "", int linea= 0): Nodo(simbolo, linea), izq(NULL), der(NULL){}
    ~Expresion(){ delete izq; delete der; }
};

class Identificador: public Expresion{
public:
    Identificador(const string &simbolo, int linea): Expresion(simbolo, linea){}
    void muestra(){ etiqueta("<ID> " + simbolo); }
    void validaTipos();
};

class Entero: public Expresion{
public:
    Entero(const string &simbolo, int linea): Expresion(simbolo, linea){}
    void muestra(){ etiqueta("<Entero> " + simbolo); }
    void validaTipos(){ tipoDato= 'i'; }
};

class Real: public Expresion{
public:
    Real(const string &simbolo, int linea): Expresion(simbolo, linea){}
    void muestra(){ etiqueta("<Real> " + simbolo); }
    void validaTipos(){ tipoDato= 'f'; }
};

class Cadena: public Expresion{
public:
    Cadena(const string &simbolo, int linea): Expresion(simbolo, linea){}
    void muestra(){ etiqueta("<Cadena> " + simbolo); }
    void validaTipos(){ tipoDato= 's'; }
};

// -x  +x
class Signo: public Expresion{
public:
    Signo(const string &op, Expresion *e, int linea): Expresion(op, linea){ izq= e; }
    void muestra();
    void validaTipos();
};

// !x
class Not: public Expresion{
public:
    Not(Expresion *e, int linea): Expresion("!", linea){ izq= e; }
    void muestra();
    void validaTipos();
};

// Operación binaria: aritmética, relacional, igualdad o lógica
class OpBinaria: public Expresion{
public:
    enum Categoria { ARITMETICA, RELACIONAL, IGUALDAD, LOGICA };
    Categoria categoria;

    OpBinaria(Categoria c, const string &op, Expresion *i, Expresion *d, int linea): Expresion(op, linea), categoria(c){
        izq= i;
        der= d;
    }
    string nombre();
    void muestra();
    void validaTipos();
};

// f(a, b)   (los argumentos se encadenan con 'sig')
class LlamadaFunc: public Expresion{
public:
    Expresion *argumentos;
    LlamadaFunc(const string &nombre, Expresion *argumentos, int linea): Expresion(nombre, linea), argumentos(argumentos){}
    ~LlamadaFunc(){ delete argumentos; }
    void muestra();
    void validaTipos();
};

// ---------------------------------------------------------------------------
// Definiciones
// ---------------------------------------------------------------------------
class DefVar: public Nodo{
public:
    string tipo;
    Identificador *listaVar;        // a -> b -> c
    DefVar(const string &tipo, Identificador *listaVar, int linea): Nodo("", linea), tipo(tipo), listaVar(listaVar){}
    ~DefVar(){ delete listaVar; }
    void muestra();
    void validaTipos();
};

class Parametro: public Nodo{
public:
    string tipo;
    Parametro(const string &tipo, const string &nombre, int linea): Nodo(nombre, linea), tipo(tipo){}
    void muestra(){ etiqueta("<Parametro> " + tipo + " " + simbolo); }
    string cadTipos();              // tipos de esta lista de parámetros, ej. "if"
};

class DefFunc: public Nodo{
public:
    string tipo;
    Parametro *parametros;
    Nodo *cuerpo;                   // definiciones locales y sentencias
    DefFunc(const string &tipo, const string &nombre, Parametro *parametros, Nodo *cuerpo, int linea):
        Nodo(nombre, linea), tipo(tipo), parametros(parametros), cuerpo(cuerpo){}
    ~DefFunc(){ delete parametros; delete cuerpo; }
    void muestra();
    void validaTipos();
};

// ---------------------------------------------------------------------------
// Sentencias
// ---------------------------------------------------------------------------
class Asignacion: public Nodo{
public:
    Identificador *id;
    Expresion *expresion;
    Asignacion(Identificador *id, Expresion *expresion, int linea): Nodo("=", linea), id(id), expresion(expresion){}
    ~Asignacion(){ delete id; delete expresion; }
    void muestra();
    void validaTipos();
};

class If: public Nodo{
public:
    Expresion *condicion;
    Nodo *entonces, *sino;
    If(Expresion *c, Nodo *entonces, Nodo *sino, int linea): Nodo("if", linea), condicion(c), entonces(entonces), sino(sino){}
    ~If(){ delete condicion; delete entonces; delete sino; }
    void muestra();
    void validaTipos();
};

class While: public Nodo{
public:
    Expresion *condicion;
    Nodo *cuerpo;
    While(Expresion *c, Nodo *cuerpo, int linea): Nodo("while", linea), condicion(c), cuerpo(cuerpo){}
    ~While(){ delete condicion; delete cuerpo; }
    void muestra();
    void validaTipos();
};

class Regresa: public Nodo{
public:
    Expresion *expresion;           // NULL en "return;"
    Regresa(Expresion *e, int linea): Nodo("return", linea), expresion(e){}
    ~Regresa(){ delete expresion; }
    void muestra();
    void validaTipos();
};

// Llamada a función usada como sentencia:  f(x);
class SentenciaLlamada: public Nodo{
public:
    LlamadaFunc *llamada;
    SentenciaLlamada(LlamadaFunc *llamada): Nodo("", llamada->linea), llamada(llamada){}
    ~SentenciaLlamada(){ delete llamada; }
    void muestra(){ llamada->muestra(); }
    void validaTipos(){ llamada->validaTipos(); tipoDato= 'v'; }
};

#endif
