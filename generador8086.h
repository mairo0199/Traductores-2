#ifndef _GENERADOR8086
#define _GENERADOR8086

#include <map>
#include <sstream>
#include <string>

#include "arbol.h"

using namespace std;

/*
  Generador de código para emu8086 (procesador 8086, 16 bits, DOS).

  Diferencias con el generador de MASM 32 bits:
   - Solo instrucciones del 8086 (sin setcc, movzx, push inmediato ni [sp]).
   - Enteros de 16 bits (-32768 a 32767). NO hay float: emu8086 no emula la FPU.
   - imprime() usa rutinas propias con int 21h (función 02h: escribir carácter).
   - Los saltos condicionales del 8086 solo alcanzan ±127 bytes, así que los
     saltos de if/while/&&/|| usan "jcc inverso + jmp" para llegar lejos.

  Convenciones:
   - Cada expresión deja su resultado (16 bits) en el tope de la pila.
   - Funciones: marco con bp; argumentos de izquierda a derecha; el llamador
     los saca; el valor de retorno va en ax.
       parámetro i de n  -> [bp + 4 + 2*(n-1-i)]
       variable local k  -> [bp - 2*k]
   - emu8086 no distingue mayúsculas de minúsculas, así que cada nombre se
     convierte en uno único: g<n>_<nombre> (globales) y fn<n>_<nombre> (funciones).
*/
class Generador8086{
private:
    stringstream codigo, datos;
    int contEtiquetas, contConstantes;

    map<string, int>    locales;       // variable local -> desplazamiento respecto a bp
    map<string, string> globales;      // nombre -> etiqueta en .data
    map<string, string> funciones;     // nombre -> etiqueta del procedimiento
    string funcionActual;

    string nuevaEtiqueta();
    void emite(const string &instruccion);
    void comentario(const string &texto);
    void etiqueta(const string &nombre);
    void saltaSiCero(const string &destino);       // ax == 0 -> destino (salto lejano)
    void saltaSiNoCero(const string &destino);     // ax != 0 -> destino (salto lejano)

    string direccion(const string &variable);
    string constanteCadena(const string &lexema);
    bool   revisaSoportado(Nodo *arbol);

    void generaFuncion(DefFunc *f);
    void generaLista(Nodo *lista);
    void generaSentencia(Nodo *s);
    void generaExpresion(Expresion *e);
    void generaOpBinaria(OpBinaria *op);
    void generaLlamada(LlamadaFunc *ll);
    void generaImprime(LlamadaFunc *ll);

public:
    string mensajeError;

    Generador8086();
    bool genera(Nodo *arbol, const string &archivoAsm, const string &archivoFuente);
};

#endif
