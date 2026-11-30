#ifndef _GENERADOR
#define _GENERADOR

#include <map>
#include <set>
#include <sstream>
#include <string>

#include "arbol.h"

using namespace std;

/*
  Generador de código: MASM x86 de 32 bits (ml.exe).

  Convenciones del código generado:
   - Todo valor ocupa 32 bits: int = DWORD, float = REAL4 (sus bits en un DWORD),
     cadena = dirección (offset) del texto.
   - Cada expresión deja su resultado en el TOPE DE LA PILA (push).
     Los operadores binarios sacan sus dos operandos y meten el resultado.
   - Los float se operan con la FPU x87 (fld / fadd / fcomp ...).
   - Funciones: marco con ebp. Los argumentos se meten de izquierda a derecha
     y el llamador los saca; el valor de retorno va en eax.
       parámetro i de n  -> [ebp + 8 + 4*(n-1-i)]
       variable local k  -> [ebp - 4*k]
   - Nombres: variables globales v_<nombre>, funciones f_<nombre>
     (así no chocan con palabras reservadas de MASM).
   - imprime(a, b, ...) usa printf de la biblioteca de C.
*/
class Generador{
private:
    stringstream codigo, datos;
    int contEtiquetas, contConstantes;

    map<string, int> locales;          // variable -> desplazamiento respecto a ebp
    set<string> globales;
    string funcionActual;

    string nuevaEtiqueta();
    void emite(const string &instruccion);
    void comentario(const string &texto);
    void etiqueta(const string &nombre);

    string direccion(const string &variable);
    string constanteFloat(const string &lexema);
    string constanteCadena(const string &lexema);

    void generaFuncion(DefFunc *f);
    void generaLista(Nodo *lista);
    void generaSentencia(Nodo *s);
    void generaExpresion(Expresion *e);
    void generaOpBinaria(OpBinaria *op);
    void generaLlamada(LlamadaFunc *ll);
    void generaImprime(LlamadaFunc *ll);

public:
    string mensajeError;

    Generador();
    bool genera(Nodo *arbol, const string &archivoAsm, const string &archivoFuente);
};

#endif
