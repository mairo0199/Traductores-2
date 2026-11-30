#include "sintactico.h"
#include "lexico.h"

#include <iomanip>
#include <iostream>
#include <sstream>

Sintactico::Sintactico(GramaticaLR &g): gramatica(g), mostrarTraza(false){}

// Une dos listas encadenadas con 'sig':  a -> ... -> b
static Nodo* encadena(Nodo *a, Nodo *b){
    if (a == NULL) return b;
    Nodo *p= a;
    while (p->sig != NULL) p= p->sig;
    p->sig= b;
    return a;
}

static string aTexto(int n){
    stringstream ss;
    ss << n;
    return ss.str();
}

/*
  Construcción del nodo para cada regla de compilador.inf.
  rhs[i] es el i-ésimo símbolo del lado derecho:
     N(i) = subárbol de un no terminal,   T(i) = terminal (simbolo y linea)
*/
Nodo* Sintactico::construyeNodo(int regla, vector<ElementoPila*> &rhs){
    #define N(i) (rhs[i]->nodo)
    #define T(i) (rhs[i])
    #define E(i) ((Expresion*)rhs[i]->nodo)

    switch (regla){
        // --- Reglas que solo pasan el subárbol hacia arriba ---
        case 1:   // <programa> ::= <Definiciones>
        case 4:   // <Definicion> ::= <DefVar>
        case 5:   // <Definicion> ::= <DefFunc>
        case 17:  // <DefLocal> ::= <DefVar>
        case 18:  // <DefLocal> ::= <Sentencia>
        case 30:  // <ValorRegresa> ::= <Expresion>
        case 35:  // <Termino> ::= <LlamadaFunc>
        case 41:  // <SentenciaBloque> ::= <Sentencia>
        case 42:  // <SentenciaBloque> ::= <Bloque>
        case 52:  // <Expresion> ::= <Termino>
            return N(0);

        case 14:  // <BloqFunc> ::= { <DefLocales> }
        case 27:  // <Otro> ::= else <SentenciaBloque>
        case 28:  // <Bloque> ::= { <Sentencias> }
        case 43:  // <Expresion> ::= ( <Expresion> )
            return N(1);

        // --- Producciones vacías ---
        case 2: case 7: case 10: case 12: case 15: case 19: case 26: case 29: case 31: case 33:
            return NULL;

        // --- Listas ---
        case 3:   // <Definiciones> ::= <Definicion> <Definiciones>
        case 16:  // <DefLocales> ::= <DefLocal> <DefLocales>
        case 20:  // <Sentencias> ::= <Sentencia> <Sentencias>
            return encadena(N(0), N(1));

        case 6: { // <DefVar> ::= tipo identificador <ListaVar> ;
            Identificador *id= new Identificador(T(1)->simbolo, T(1)->linea);
            id->sig= N(2);
            return new DefVar(T(0)->simbolo, id, T(0)->linea);
        }
        case 8: { // <ListaVar> ::= , identificador <ListaVar>
            Identificador *id= new Identificador(T(1)->simbolo, T(1)->linea);
            id->sig= N(2);
            return id;
        }
        case 9:   // <DefFunc> ::= tipo identificador ( <Parametros> ) <BloqFunc>
            return new DefFunc(T(0)->simbolo, T(1)->simbolo, (Parametro*)N(3), N(5), T(1)->linea);

        case 11: { // <Parametros> ::= tipo identificador <ListaParam>
            Parametro *p= new Parametro(T(0)->simbolo, T(1)->simbolo, T(1)->linea);
            p->sig= N(2);
            return p;
        }
        case 13: { // <ListaParam> ::= , tipo identificador <ListaParam>
            Parametro *p= new Parametro(T(1)->simbolo, T(2)->simbolo, T(2)->linea);
            p->sig= N(3);
            return p;
        }

        // --- Sentencias ---
        case 21:  // <Sentencia> ::= identificador = <Expresion> ;
            return new Asignacion(new Identificador(T(0)->simbolo, T(0)->linea), E(2), T(1)->linea);
        case 22:  // <Sentencia> ::= if ( <Expresion> ) <SentenciaBloque> <Otro>
            return new If(E(2), N(4), N(5), T(0)->linea);
        case 23:  // <Sentencia> ::= while ( <Expresion> ) <Bloque>
            return new While(E(2), N(4), T(0)->linea);
        case 24:  // <Sentencia> ::= return <ValorRegresa> ;
            return new Regresa(E(1), T(0)->linea);
        case 25:  // <Sentencia> ::= <LlamadaFunc> ;
            return new SentenciaLlamada((LlamadaFunc*)N(0));

        // --- Argumentos ---
        case 32:  // <Argumentos> ::= <Expresion> <ListaArgumentos>
            N(0)->sig= N(1);
            return N(0);
        case 34:  // <ListaArgumentos> ::= , <Expresion> <ListaArgumentos>
            N(1)->sig= N(2);
            return N(1);

        // --- Términos ---
        case 36: return new Identificador(T(0)->simbolo, T(0)->linea);
        case 37: return new Entero(T(0)->simbolo, T(0)->linea);
        case 38: return new Real(T(0)->simbolo, T(0)->linea);
        case 39: return new Cadena(T(0)->simbolo, T(0)->linea);
        case 40:  // <LlamadaFunc> ::= identificador ( <Argumentos> )
            return new LlamadaFunc(T(0)->simbolo, E(2), T(0)->linea);

        // --- Expresiones ---
        case 44: return new Signo(T(0)->simbolo, E(1), T(0)->linea);
        case 45: return new Not(E(1), T(0)->linea);
        case 46: return new OpBinaria(OpBinaria::ARITMETICA, T(1)->simbolo, E(0), E(2), T(1)->linea);
        case 47: return new OpBinaria(OpBinaria::ARITMETICA, T(1)->simbolo, E(0), E(2), T(1)->linea);
        case 48: return new OpBinaria(OpBinaria::RELACIONAL, T(1)->simbolo, E(0), E(2), T(1)->linea);
        case 49: return new OpBinaria(OpBinaria::IGUALDAD,   T(1)->simbolo, E(0), E(2), T(1)->linea);
        case 50: return new OpBinaria(OpBinaria::LOGICA,     T(1)->simbolo, E(0), E(2), T(1)->linea);
        case 51: return new OpBinaria(OpBinaria::LOGICA,     T(1)->simbolo, E(0), E(2), T(1)->linea);
    }

    #undef N
    #undef T
    #undef E
    return NULL;
}

static string accionAcad(int accion){
    stringstream ss;
    if (accion > 0)        ss << "d" << accion;
    else if (accion == -1) ss << "acept";
    else if (accion < 0)   ss << "r" << (-accion - 1);
    else                   ss << "error";
    return ss.str();
}

Nodo* Sintactico::analiza(const string &fuente, bool &ok){
    Pila pila;
    Lexico lexico(fuente);
    int paso= 0;
    ok= false;
    mensajeError= "";

    if (mostrarTraza){
        cout << left << setw(6) << "Paso" << setw(14) << "Entrada" << setw(62) << "Accion" << "Pila" << endl;
        cout << string(130, '-') << endl;
    }

    pila.push(new Terminal(TipoSimbolo::PESOS, "$", 0));
    pila.push(new Estado(0));
    lexico.sigSimbolo();

    while (true){
        if (lexico.tipo == TipoSimbolo::ERROR){
            mensajeError= "Error lexico en la linea " + aTexto(lexico.lineaSimbolo) +
                          ": simbolo no valido '" + lexico.simbolo + "'";
            return NULL;
        }

        int fila= pila.top()->id;
        int columna= lexico.tipo;
        int accion= gramatica.accion(fila, columna);

        if (mostrarTraza){
            string texto= accionAcad(accion);
            if (accion < -1){
                int r= -accion - 2;
                texto+= "  " + (gramatica.textoRegla[r].empty() ? "<" + gramatica.nombreRegla[r] + ">" : gramatica.textoRegla[r]);
            }
            cout << left << setw(6) << ++paso << setw(14) << lexico.simbolo << setw(60) << texto << "  " << pila.aCadena() << endl;
        }

        if (accion > 0){                                      // desplazamiento
            pila.push(new Terminal(columna, lexico.simbolo, lexico.lineaSimbolo));
            pila.push(new Estado(accion));
            lexico.sigSimbolo();
        }
        else if (accion == -1){                               // aceptación
            delete pila.pop();                                // estado
            ElementoPila *programa= pila.pop();               // <programa> con el árbol
            Nodo *arbol= programa->nodo;
            delete programa;
            ok= true;
            return arbol;
        }
        else if (accion < 0){                                 // reducción
            int r= -accion - 2;
            int n= gramatica.lonRegla[r];

            // Saca los n símbolos (con sus estados) en el orden de la regla
            vector<ElementoPila*> rhs(n);
            for (int i= n - 1; i >= 0; i--){
                delete pila.pop();                            // estado
                rhs[i]= pila.pop();                           // símbolo
            }

            Nodo *nodo= construyeNodo(r + 1, rhs);
            for (int i= 0; i < n; i++) delete rhs[i];        // los nodos pasan al nuevo subárbol

            fila= pila.top()->id;
            columna= gramatica.idRegla[r];
            int transicion= gramatica.accion(fila, columna);
            if (transicion <= 0){
                mensajeError= "Error interno: no hay transicion para <" + gramatica.nombreRegla[r] + ">";
                delete nodo;
                return NULL;
            }

            NoTerminal *nt= new NoTerminal(columna, gramatica.nombreRegla[r]);
            nt->nodo= nodo;
            pila.push(nt);
            pila.push(new Estado(transicion));
        }
        else{                                                 // celda vacía
            if (lexico.tipo == TipoSimbolo::PESOS)
                mensajeError= "Error sintactico: el programa termina antes de tiempo (falta cerrar algo)";
            else
                mensajeError= "Error sintactico en la linea " + aTexto(lexico.lineaSimbolo) +
                              ": no se esperaba '" + lexico.simbolo + "'";
            return NULL;
        }
    }
}
