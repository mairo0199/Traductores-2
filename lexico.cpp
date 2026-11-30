#include <cctype>
#include "lexico.h"

// Carácter centinela que devuelve sigCaracter() cuando se acaba la entrada
static const char FIN = '\0';

Lexico::Lexico(string fuente){
    entrada(fuente);
}

Lexico::Lexico(){
    entrada("");
}

void Lexico::entrada(string fuente){
    ind= 0;
    linea= 1;
    lineaSimbolo= 1;
    this->fuente= fuente;
    simbolo= "";
    tipo= TipoSimbolo::ERROR;
}

string Lexico::tipoAcad(int tipo){
    switch (tipo){
        case TipoSimbolo::IDENTIFICADOR: return "Identificador";
        case TipoSimbolo::ENTERO:        return "Entero";
        case TipoSimbolo::REAL:          return "Real";
        case TipoSimbolo::CADENA:        return "Cadena";
        case TipoSimbolo::TIPO:          return "Tipo de dato";
        case TipoSimbolo::OPSUMA:        return "Op. Adicion";
        case TipoSimbolo::OPMUL:         return "Op. Multiplicacion";
        case TipoSimbolo::OPRELAC:       return "Op. Relacional";
        case TipoSimbolo::OPOR:          return "Op. Or";
        case TipoSimbolo::OPAND:         return "Op. And";
        case TipoSimbolo::OPNOT:         return "Op. Not";
        case TipoSimbolo::OPIGUALDAD:    return "Op. Igualdad";
        case TipoSimbolo::PUNTOYCOMA:    return "Punto y coma";
        case TipoSimbolo::COMA:          return "Coma";
        case TipoSimbolo::PARENT_ABRE:   return "Parentesis abre";
        case TipoSimbolo::PARENT_CIERRA: return "Parentesis cierra";
        case TipoSimbolo::LLAVE_ABRE:    return "Llave abre";
        case TipoSimbolo::LLAVE_CIERRA:  return "Llave cierra";
        case TipoSimbolo::ASIGNACION:    return "Op. Asignacion";
        case TipoSimbolo::IF:            return "Palabra reservada if";
        case TipoSimbolo::WHILE:         return "Palabra reservada while";
        case TipoSimbolo::RETURN:        return "Palabra reservada return";
        case TipoSimbolo::ELSE:          return "Palabra reservada else";
        case TipoSimbolo::PESOS:         return "Fin de la Entrada";
        default:                         return "Error";
    }
}

int Lexico::palabraReservada(const string &s){
    if (s == "int" || s == "float" || s == "void") return TipoSimbolo::TIPO;
    if (s == "if")     return TipoSimbolo::IF;
    if (s == "while")  return TipoSimbolo::WHILE;
    if (s == "return") return TipoSimbolo::RETURN;
    if (s == "else")   return TipoSimbolo::ELSE;
    return TipoSimbolo::IDENTIFICADOR;
}

/*
 Autómata:
  0  : estado inicial
  1  : identificador / palabra reservada   letra (letra|digito)*
  2  : entero                              digito+
  3  : entero seguido de '.' (espera dígito)
  4  : real                                entero.entero
  5  : dentro de una cadena "..."
  6  : leído '<' o '>'   (puede seguir '=')
  7  : leído '='         (puede seguir '=')
  8  : leído '!'         (puede seguir '=')
  9  : leído '&'         (debe seguir '&')
  10 : leído '|'         (debe seguir '|')
  11 : leído '/'         ('/' -> comentario de línea, '*' -> de bloque, otro -> división)
  12 : dentro de un comentario de línea   (de "//" hasta el salto de línea)
  13 : dentro de un comentario de bloque  (de "/" "*" hasta "*" "/")
  14 : comentario de bloque, leído '*'    (si sigue '/', termina el comentario)

 Los comentarios se descartan igual que los espacios: no producen símbolo.
*/
int Lexico::sigSimbolo(){
    estado= 0;
    continua= true;
    simbolo= "";
    tipo= TipoSimbolo::ERROR;

    while (continua){
        c= sigCaracter();

        switch (estado){
            case 0:
                if (esEspacio(c)){                                   // se ignoran
                    if (c == '\n') linea++;
                    break;
                }
                lineaSimbolo= linea;
                if (c == FIN)  { simbolo= "$"; tipo= TipoSimbolo::PESOS; continua= false; }
                else if (esLetra(c))  sigEstado(1);
                else if (esDigito(c)) sigEstado(2);
                else if (c == '"')    sigEstado(5);
                else if (c == '<' || c == '>') sigEstado(6);
                else if (c == '=')    sigEstado(7);
                else if (c == '!')    sigEstado(8);
                else if (c == '&')    sigEstado(9);
                else if (c == '|')    sigEstado(10);
                else if (c == '+' || c == '-') aceptacion(TipoSimbolo::OPSUMA);
                else if (c == '/')    sigEstado(11);                 // división o comentario
                else if (c == '*')    aceptacion(TipoSimbolo::OPMUL);
                else if (c == ';') aceptacion(TipoSimbolo::PUNTOYCOMA);
                else if (c == ',') aceptacion(TipoSimbolo::COMA);
                else if (c == '(') aceptacion(TipoSimbolo::PARENT_ABRE);
                else if (c == ')') aceptacion(TipoSimbolo::PARENT_CIERRA);
                else if (c == '{') aceptacion(TipoSimbolo::LLAVE_ABRE);
                else if (c == '}') aceptacion(TipoSimbolo::LLAVE_CIERRA);
                else aceptacion(TipoSimbolo::ERROR);                 // carácter no válido
                break;

            case 1:
                if (esLetra(c) || esDigito(c)) sigEstado(1);
                else retroceso(palabraReservada(simbolo));
                break;

            case 2:
                if (esDigito(c))   sigEstado(2);
                else if (c == '.') sigEstado(3);
                else retroceso(TipoSimbolo::ENTERO);
                break;

            case 3:
                if (esDigito(c)) sigEstado(4);
                else retroceso(TipoSimbolo::ERROR);                  // ej. "12." sin decimales
                break;

            case 4:
                if (esDigito(c)) sigEstado(4);
                else retroceso(TipoSimbolo::REAL);
                break;

            case 5:
                if (c == '"')      aceptacion(TipoSimbolo::CADENA);
                else if (c == FIN) retroceso(TipoSimbolo::ERROR);    // cadena sin cerrar
                else { if (c == '\n') linea++; sigEstado(5); }
                break;

            case 6:
                if (c == '=') aceptacion(TipoSimbolo::OPRELAC);      // <=  >=
                else retroceso(TipoSimbolo::OPRELAC);                // <   >
                break;

            case 7:
                if (c == '=') aceptacion(TipoSimbolo::OPIGUALDAD);   // ==
                else retroceso(TipoSimbolo::ASIGNACION);             // =
                break;

            case 8:
                if (c == '=') aceptacion(TipoSimbolo::OPIGUALDAD);   // !=
                else retroceso(TipoSimbolo::OPNOT);                  // !
                break;

            case 9:
                if (c == '&') aceptacion(TipoSimbolo::OPAND);        // &&
                else retroceso(TipoSimbolo::ERROR);                  // & solo
                break;

            case 10:
                if (c == '|') aceptacion(TipoSimbolo::OPOR);         // ||
                else retroceso(TipoSimbolo::ERROR);                  // | solo
                break;

            case 11:
                if (c == '/')      { estado= 12; simbolo= ""; }      // inicia  // comentario
                else if (c == '*') { estado= 13; simbolo= ""; }      // inicia  /* comentario
                else retroceso(TipoSimbolo::OPMUL);                  // era la división '/'
                break;

            case 12:                                                 // comentario de línea
                if (c == '\n' || c == FIN){
                    if (c != FIN) ind--;                             // el salto de línea se procesa como espacio
                    estado= 0;
                }
                break;

            case 13:                                                 // comentario de bloque
                if (c == '*') estado= 14;
                else if (c == FIN){                                  // nunca se cerró
                    simbolo= "/* (comentario sin cerrar)";
                    tipo= TipoSimbolo::ERROR;
                    continua= false;
                }
                else if (c == '\n') linea++;
                break;

            case 14:                                                 // comentario de bloque, después de '*'
                if (c == '/') estado= 0;                             // fin del comentario
                else if (c == '*') ;                                 // sigue en 14:  ***/
                else if (c == FIN){
                    simbolo= "/* (comentario sin cerrar)";
                    tipo= TipoSimbolo::ERROR;
                    continua= false;
                }
                else{
                    if (c == '\n') linea++;
                    estado= 13;
                }
                break;
        }
    }

    return tipo;
}

char Lexico::sigCaracter(){
    if (terminado()) return FIN;
    return fuente[ind++];
}

// Avanza al siguiente estado y agrega el carácter actual al símbolo
void Lexico::sigEstado(int estado){
    this->estado= estado;
    simbolo+= c;
}

// Acepta incluyendo el carácter actual en el símbolo
void Lexico::aceptacion(int tipo){
    simbolo+= c;
    this->tipo= tipo;
    continua= false;
}

// Acepta SIN el carácter actual (lo devuelve a la entrada)
void Lexico::retroceso(int tipo){
    if (c != FIN) ind--;
    this->tipo= tipo;
    continua= false;
}

bool Lexico::terminado(){ // fin de cadena
    return ind >= fuente.length();
}

bool Lexico::esLetra(char c){
    return isalpha((unsigned char)c) || c == '_';
}

bool Lexico::esDigito(char c){
    return isdigit((unsigned char)c) != 0;
}

bool Lexico::esEspacio(char c){
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}
