#include "arbol.h"
#include "tablaSimbolos.h"

#include <sstream>

// ---------------------------------------------------------------------------
// Utilidades
// ---------------------------------------------------------------------------
void Nodo::error(int linea, const string &mensaje){
    tablaSimbolos->error(linea, mensaje);
}

string Nodo::nombreTipo(char tipo){
    switch (tipo){
        case 'i': return "int";
        case 'f': return "float";
        case 's': return "cadena";
        case 'v': return "void";
        default:  return "error";
    }
}

char Nodo::tipoDe(const string &palabra){
    if (palabra == "int")   return 'i';
    if (palabra == "float") return 'f';
    if (palabra == "void")  return 'v';
    return 'e';
}

static string aTexto(int n){
    stringstream ss;
    ss << n;
    return ss.str();
}

static bool esNumerico(char t){ return t == 'i' || t == 'f'; }

// ---------------------------------------------------------------------------
// Expresiones
// ---------------------------------------------------------------------------
void Identificador::validaTipos(){
    Variable *v= tablaSimbolos->buscaVariable(simbolo, ambito);
    if (v != NULL){
        tipoDato= v->tipo;
        return;
    }
    tipoDato= 'e';
    if (tablaSimbolos->funcionDefinida(simbolo))
        error(linea, "\"" + simbolo + "\" es una funcion, no una variable (falta llamarla con parentesis)");
    else
        error(linea, "variable \"" + simbolo + "\" no definida" + (ambito.empty() ? "" : " (en la funcion " + ambito + ")"));
}

void Signo::muestra(){
    etiqueta("<Signo> " + simbolo);
    sangria++; izq->muestra(); sangria--;
}

void Signo::validaTipos(){
    izq->validaTipos();
    if (esNumerico(izq->tipoDato)) tipoDato= izq->tipoDato;
    else{
        if (izq->tipoDato != 'e')
            error(linea, "el signo '" + simbolo + "' requiere un numero y recibe " + nombreTipo(izq->tipoDato));
        tipoDato= 'e';
    }
}

void Not::muestra(){
    etiqueta("<Not> !");
    sangria++; izq->muestra(); sangria--;
}

void Not::validaTipos(){
    izq->validaTipos();
    if (izq->tipoDato == 'i') tipoDato= 'i';
    else{
        if (izq->tipoDato != 'e')
            error(linea, "el operador '!' requiere un int y recibe " + nombreTipo(izq->tipoDato));
        tipoDato= 'e';
    }
}

string OpBinaria::nombre(){
    switch (categoria){
        case ARITMETICA: return (simbolo == "+" || simbolo == "-") ? "Suma" : "Multiplicacion";
        case RELACIONAL: return "Relacional";
        case IGUALDAD:   return "Igualdad";
        default:         return "Logico";
    }
}

void OpBinaria::muestra(){
    etiqueta("<" + nombre() + "> " + simbolo);
    sangria++;
    izq->muestra();
    der->muestra();
    sangria--;
}

/*
  Reglas de tipos:
    aritmética  (+ - * /)      int op int -> int,  float op float -> float
    relacional  (< <= > >=)    números del mismo tipo -> int
    igualdad    (== !=)        operandos del mismo tipo -> int
    lógica      (&& ||)        int op int -> int
*/
void OpBinaria::validaTipos(){
    izq->validaTipos();
    der->validaTipos();
    char a= izq->tipoDato, b= der->tipoDato;

    if (a == 'e' || b == 'e'){ tipoDato= 'e'; return; }    // ya se reportó abajo

    bool ok= false;
    switch (categoria){
        case ARITMETICA: ok= esNumerico(a) && a == b; tipoDato= a;   break;
        case RELACIONAL: ok= esNumerico(a) && a == b; tipoDato= 'i'; break;
        case IGUALDAD:   ok= a != 'v' && a == b;      tipoDato= 'i'; break;
        case LOGICA:     ok= a == 'i' && b == 'i';    tipoDato= 'i'; break;
    }

    if (!ok){
        tipoDato= 'e';
        error(linea, "tipos incompatibles en '" + simbolo + "': " + nombreTipo(a) + " " + simbolo + " " + nombreTipo(b));
    }
}

void LlamadaFunc::muestra(){
    etiqueta("<Llamada> " + simbolo);
    sangria++;
    muestraLista(argumentos);
    sangria--;
}

void LlamadaFunc::validaTipos(){
    // Tipos de los argumentos
    string tiposArgs;
    bool hayError= false;
    for (Nodo *a= argumentos; a != NULL; a= a->sig){
        a->validaTipos();
        tiposArgs+= a->tipoDato;
        if (a->tipoDato == 'e') hayError= true;
    }

    // imprime(a, b, ...): función predefinida; acepta uno o más int, float o cadenas
    if (simbolo == "imprime"){
        tipoDato= 'v';
        if (argumentos == NULL)
            error(linea, "imprime necesita al menos un argumento");
        int k= 1;
        for (Nodo *a= argumentos; a != NULL; a= a->sig, k++)
            if (a->tipoDato == 'v')
                error(linea, "el argumento " + aTexto(k) + " de imprime no tiene valor (es void)");
        return;
    }

    Funcion *f= tablaSimbolos->buscaFuncion(simbolo);
    if (f == NULL){
        tipoDato= 'e';
        if (tablaSimbolos->buscaVariable(simbolo, ambito))
            error(linea, "\"" + simbolo + "\" es una variable, no una funcion");
        else
            error(linea, "funcion \"" + simbolo + "\" no definida");
        return;
    }

    tipoDato= f->tipo;
    if (hayError) return;

    if (tiposArgs.size() != f->parametros.size()){
        error(linea, "la funcion " + simbolo + " espera " + aTexto((int)f->parametros.size()) +
                     " argumento(s) y recibe " + aTexto((int)tiposArgs.size()));
        return;
    }
    for (size_t i= 0; i < tiposArgs.size(); i++)
        if (tiposArgs[i] != f->parametros[i])
            error(linea, "argumento " + aTexto((int)i + 1) + " de " + simbolo + ": se esperaba " +
                         nombreTipo(f->parametros[i]) + " y se recibe " + nombreTipo(tiposArgs[i]));
}

// ---------------------------------------------------------------------------
// Definiciones
// ---------------------------------------------------------------------------
void DefVar::muestra(){
    etiqueta("<DefVar> " + tipo);
    sangria++;
    muestraLista(listaVar);
    sangria--;
}

void DefVar::validaTipos(){
    tipoDato= tipoDe(tipo);
    tablaSimbolos->agrega(this);
}

string Parametro::cadTipos(){
    string cad;
    for (Nodo *p= this; p != NULL; p= p->sig)
        cad+= tipoDe(((Parametro*)p)->tipo);
    return cad;
}

void DefFunc::muestra(){
    etiqueta("<DefFunc> " + tipo + " " + simbolo);
    sangria++;
    if (parametros){
        etiqueta("<Parametros>");
        sangria++; muestraLista(parametros); sangria--;
    }
    etiqueta("<Bloque>");
    sangria++;
    if (cuerpo) muestraLista(cuerpo);
    else        etiqueta("(vacio)");
    sangria--;
    sangria--;
}

void DefFunc::validaTipos(){
    tipoDato= tipoDe(tipo);
    bool redefinida= tablaSimbolos->funcionDefinida(simbolo);
    tablaSimbolos->agrega(this);

    // Si la función está redefinida se valida su cuerpo en un ámbito aparte,
    // para no mezclar sus variables con las de la primera definición.
    ambito= redefinida ? simbolo + " (redefinida)" : simbolo;
    if (parametros) tablaSimbolos->agrega(parametros);
    validaLista(cuerpo);
    ambito= "";
}

// ---------------------------------------------------------------------------
// Sentencias
// ---------------------------------------------------------------------------
void Asignacion::muestra(){
    etiqueta("<Asignacion> =");
    sangria++;
    id->muestra();
    expresion->muestra();
    sangria--;
}

void Asignacion::validaTipos(){
    id->validaTipos();
    expresion->validaTipos();
    char a= id->tipoDato, b= expresion->tipoDato;

    if (a != 'e' && b != 'e' && a != b)
        error(linea, "asignacion incompatible: \"" + id->simbolo + "\" es " + nombreTipo(a) +
                     " y la expresion es " + nombreTipo(b));
    tipoDato= 'v';
}

static void validaCondicion(Expresion *c, const string &sentencia, int linea){
    c->validaTipos();
    if (c->tipoDato != 'e' && c->tipoDato != 'i')
        Nodo::error(linea, "la condicion del " + sentencia + " debe ser int (resultado de una comparacion) y es " +
                           Nodo::nombreTipo(c->tipoDato));
}

void If::muestra(){
    etiqueta("<If>");
    sangria++;
    etiqueta("<Condicion>");
    sangria++; condicion->muestra(); sangria--;
    etiqueta("<Entonces>");
    sangria++; if (entonces) muestraLista(entonces); else etiqueta("(vacio)"); sangria--;
    if (sino){
        etiqueta("<Sino>");
        sangria++; muestraLista(sino); sangria--;
    }
    sangria--;
}

void If::validaTipos(){
    validaCondicion(condicion, "if", linea);
    validaLista(entonces);
    validaLista(sino);
    tipoDato= 'v';
}

void While::muestra(){
    etiqueta("<While>");
    sangria++;
    etiqueta("<Condicion>");
    sangria++; condicion->muestra(); sangria--;
    etiqueta("<Bloque>");
    sangria++; if (cuerpo) muestraLista(cuerpo); else etiqueta("(vacio)"); sangria--;
    sangria--;
}

void While::validaTipos(){
    validaCondicion(condicion, "while", linea);
    validaLista(cuerpo);
    tipoDato= 'v';
}

void Regresa::muestra(){
    etiqueta("<Regresa>");
    if (expresion){
        sangria++; expresion->muestra(); sangria--;
    }
}

void Regresa::validaTipos(){
    char tipoValor= 'v';
    if (expresion){
        expresion->validaTipos();
        tipoValor= expresion->tipoDato;
    }
    tipoDato= 'v';

    if (ambito.empty()){
        error(linea, "return fuera de una funcion");
        return;
    }

    Funcion *f= tablaSimbolos->buscaFuncion(ambito);
    if (f == NULL || tipoValor == 'e') return;          // función redefinida o error ya reportado

    if (f->tipo == 'v' && expresion)
        error(linea, "la funcion " + ambito + " es void y no debe regresar un valor");
    else if (f->tipo != 'v' && !expresion)
        error(linea, "la funcion " + ambito + " debe regresar un valor " + nombreTipo(f->tipo));
    else if (expresion && tipoValor != f->tipo)
        error(linea, "la funcion " + ambito + " es " + nombreTipo(f->tipo) + " pero regresa un valor " + nombreTipo(tipoValor));
}
