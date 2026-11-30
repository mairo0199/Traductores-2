#ifndef _LEXICO
#define _LEXICO

#include <iostream>
#include <string>
using namespace std;

// Valores de tipo según la tabla del PDF (coinciden con las columnas de la tabla LR(1))
class TipoSimbolo{
public:
 static const int ERROR        = -1;
 static const int IDENTIFICADOR=  0;
 static const int ENTERO       =  1;
 static const int REAL         =  2;
 static const int CADENA       =  3;
 static const int TIPO         =  4;   // int, float, void
 static const int OPSUMA       =  5;   // + -
 static const int OPMUL        =  6;   // * /
 static const int OPRELAC      =  7;   // < <= > >=
 static const int OPOR         =  8;   // ||
 static const int OPAND        =  9;   // &&
 static const int OPNOT        = 10;   // !
 static const int OPIGUALDAD   = 11;   // == !=
 static const int PUNTOYCOMA   = 12;   // ;
 static const int COMA         = 13;   // ,
 static const int PARENT_ABRE  = 14;   // (
 static const int PARENT_CIERRA= 15;   // )
 static const int LLAVE_ABRE   = 16;   // {
 static const int LLAVE_CIERRA = 17;   // }
 static const int ASIGNACION   = 18;   // =
 static const int IF           = 19;
 static const int WHILE        = 20;
 static const int RETURN       = 21;
 static const int ELSE         = 22;
 static const int PESOS        = 23;   // $ (fin de la entrada)
};


class Lexico{
      private:
       string fuente;

       size_t ind;
       int linea;            // línea por la que va la lectura
       bool continua;
       char c;
       int estado;

       char sigCaracter();
       void sigEstado(int estado);
       void aceptacion(int tipo);
       void retroceso(int tipo);
       bool esLetra(char c);
       bool esDigito(char c);
       bool esEspacio(char c);
       int  palabraReservada(const string &s);

      public:
       string simbolo;
       int tipo;
       int lineaSimbolo;     // línea donde empieza el último símbolo leído

       Lexico(string fuente);
       Lexico();

       void entrada(string fuente);
       string tipoAcad(int tipo);

       int sigSimbolo();
       bool terminado();
};


#endif
