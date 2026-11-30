/*
  Compilador: análisis léxico + sintáctico LR(1) + árbol sintáctico + análisis semántico
              + generación de código ensamblador (MASM x86 32 bits o emu8086)

  Uso:
     Compilador [archivo_fuente] [-t] [-q] [-e] [-8086]
        archivo_fuente   código a compilar (por omisión: prueba.txt)
        -t               muestra la traza del analizador sintáctico paso a paso
        -q               no muestra el árbol sintáctico
        -e               ensambla, enlaza y ejecuta el programa generado (MASM 32 bits)
        -8086            genera código para emu8086 (solo int de 16 bits)

  El código ensamblador se escribe en salida\<nombre>.asm  (o salida\<nombre>_8086.asm)
*/
#include <cstdlib>
#include <cstring>
#include <direct.h>
#include <fstream>
#include <iostream>
#include <list>
#include <sstream>
#include <string>

#include "arbol.h"
#include "generador.h"
#include "generador8086.h"
#include "gramatica.h"
#include "sintactico.h"
#include "tablaSimbolos.h"

using namespace std;

int Nodo::sangria= 0;
TablaSimbolos *Nodo::tablaSimbolos= NULL;
string Nodo::ambito= "";

static void titulo(const string &texto){
    cout << endl << "==================== " << texto << " ====================" << endl << endl;
}

int main(int argc, char *argv[]){

    string archivo= "prueba.txt";
    bool traza= false, mostrarArbol= true, ejecutar= false, emu8086= false;

    for (int i= 1; i < argc; i++){
        if (strcmp(argv[i], "-t") == 0)      traza= true;
        else if (strcmp(argv[i], "-q") == 0) mostrarArbol= false;
        else if (strcmp(argv[i], "-e") == 0) ejecutar= true;
        else if (strcmp(argv[i], "-8086") == 0) emu8086= true;
        else archivo= argv[i];
    }

    // --- Gramática ---
    GramaticaLR gramatica;
    if (!gramatica.cargar("compilador.lr")){
        cerr << "No se pudo cargar la gramatica 'compilador.lr'." << endl;
        return 1;
    }
    gramatica.cargarTextoReglas("compilador.inf");

    // --- Código fuente ---
    ifstream f(archivo.c_str());
    if (!f){
        cerr << "No se pudo abrir el archivo fuente: " << archivo << endl;
        return 1;
    }
    stringstream ss;
    ss << f.rdbuf();

    cout << "Archivo: " << archivo << endl;

    // --- 1. Análisis léxico y sintáctico (construye el árbol) ---
    titulo("Analisis lexico y sintactico");
    Sintactico sintactico(gramatica);
    sintactico.mostrarTraza= traza;

    bool ok;
    Nodo *arbol= sintactico.analiza(ss.str(), ok);

    if (!ok){
        cout << sintactico.mensajeError << endl;
        titulo("Resultado");
        cout << "  COMPILACION FALLIDA (error lexico o sintactico)" << endl;
        return 0;
    }
    cout << (traza ? "\n" : "") << "Sintaxis correcta." << endl;

    // --- 2. Árbol sintáctico ---
    if (mostrarArbol){
        titulo("Arbol sintactico");
        if (arbol) Nodo::muestraLista(arbol);
        else       cout << "(programa vacio)" << endl;
    }

    // --- 3. Análisis semántico ---
    list<string> errores;
    TablaSimbolos tabla(&errores);
    Nodo::tablaSimbolos= &tabla;
    Nodo::ambito= "";

    Nodo::validaLista(arbol);

    titulo("Tabla de simbolos");
    tabla.muestra();

    titulo("Analisis semantico");
    if (errores.empty()) cout << "Sin errores semanticos." << endl;
    else{
        cout << "Errores semanticos (" << errores.size() << "):" << endl << endl;
        for (list<string>::iterator it= errores.begin(); it != errores.end(); it++)
            cout << "  " << *it << endl;
    }

    if (!errores.empty()){
        titulo("Resultado");
        cout << "  COMPILACION CON " << errores.size() << " ERROR(ES) SEMANTICO(S)" << endl;
        cout << "  (no se genera codigo ensamblador)" << endl;
        delete arbol;
        return 0;
    }

    // --- 4. Generación de código ensamblador (MASM x86 32 bits o emu8086) ---
    titulo(emu8086 ? "Generacion de codigo (emu8086)" : "Generacion de codigo (MASM x86 32 bits)");
    _mkdir("salida");
    string base= archivo;
    size_t barra= base.find_last_of("/\\");
    if (barra != string::npos) base= base.substr(barra + 1);
    size_t punto= base.find_last_of('.');
    if (punto != string::npos) base= base.substr(0, punto);
    string archivoAsm= "salida\\" + base + (emu8086 ? "_8086.asm" : ".asm");

    bool generado;
    string errorGen;
    if (emu8086){
        Generador8086 generador;
        generado= generador.genera(arbol, archivoAsm, archivo);
        errorGen= generador.mensajeError;
    }
    else{
        Generador generador;
        generado= generador.genera(arbol, archivoAsm, archivo);
        errorGen= generador.mensajeError;
    }
    if (generado) cout << "Codigo ensamblador generado: " << archivoAsm << endl;
    else          cout << "Error: " << errorGen << endl;
    if (generado && emu8086)
        cout << "Abre ese archivo en emu8086 y pulsa 'emulate' y despues 'run'." << endl;

    titulo("Resultado");
    if (generado) cout << "  COMPILACION EXITOSA" << endl;
    else          cout << "  COMPILACION SIN CODIGO GENERADO" << endl;

    // --- 5. Ensamblar, enlazar y ejecutar (opcional, solo MASM 32 bits) ---
    if (generado && ejecutar && emu8086)
        cout << endl << "(-e no aplica con -8086: el programa se ejecuta dentro de emu8086)" << endl;
    if (generado && ejecutar && !emu8086){
        titulo("Ejecucion del programa");
        cout.flush();
        string comando= ".\\ensamblar.bat \"" + archivoAsm + "\"";
        system(comando.c_str());
    }

    delete arbol;
    Nodo::tablaSimbolos= NULL;
    return 0;
}
