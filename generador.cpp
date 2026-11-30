#include "generador.h"

#include <cstdlib>
#include <cstring>
#include <fstream>

Generador::Generador(): contEtiquetas(0), contConstantes(0){}

static string aTexto(int n){
    stringstream ss;
    ss << n;
    return ss.str();
}

string Generador::nuevaEtiqueta(){
    return "L" + aTexto(++contEtiquetas);
}

void Generador::emite(const string &instruccion){
    codigo << "    " << instruccion << "\n";
}

void Generador::comentario(const string &texto){
    codigo << "    ; " << texto << "\n";
}

void Generador::etiqueta(const string &nombre){
    codigo << nombre << ":\n";
}

// Variable local -> [ebp±n];  global -> v_nombre
string Generador::direccion(const string &variable){
    map<string, int>::iterator it= locales.find(variable);
    if (it != locales.end()){
        int d= it->second;
        return string("dword ptr [ebp") + (d >= 0 ? "+" : "") + aTexto(d) + "]";
    }
    return "v_" + variable;
}

// Constante float: se guarda en .data como DWORD con los bits del REAL4
string Generador::constanteFloat(const string &lexema){
    float valor= (float)atof(lexema.c_str());
    unsigned int bits;
    memcpy(&bits, &valor, sizeof bits);

    char hex[16];
    sprintf_s(hex, sizeof hex, "0%08Xh", bits);

    string nombre= "c_" + aTexto(++contConstantes);
    datos << nombre << " DWORD " << hex << "    ; " << lexema << "\n";
    return nombre;
}

// Cadena: se guarda como lista de bytes (soporta \n y \t), terminada en 0
string Generador::constanteCadena(const string &lexema){
    string texto= lexema.substr(1, lexema.size() - 2);      // sin comillas
    string nombre= "s_" + aTexto(++contConstantes);

    datos << nombre << " BYTE ";
    for (size_t i= 0; i < texto.size(); i++){
        unsigned char c= texto[i];
        if (c == '\\' && i + 1 < texto.size()){
            char sig= texto[i + 1];
            if (sig == 'n'){ c= 10; i++; }
            else if (sig == 't'){ c= 9; i++; }
            else if (sig == '\\'){ c= '\\'; i++; }
        }
        datos << (int)c << ",";
    }
    datos << "0    ; " << lexema << "\n";
    return nombre;
}

// ---------------------------------------------------------------------------
// Programa
// ---------------------------------------------------------------------------
bool Generador::genera(Nodo *arbol, const string &archivoAsm, const string &archivoFuente){
    mensajeError= "";

    // Debe existir main() sin parámetros
    DefFunc *funcMain= NULL;
    for (Nodo *p= arbol; p != NULL; p= p->sig){
        DefFunc *f= dynamic_cast<DefFunc*>(p);
        if (f && f->simbolo == "main") funcMain= f;
    }
    if (funcMain == NULL){
        mensajeError= "no se puede generar codigo: falta la funcion main()";
        return false;
    }
    if (funcMain->parametros != NULL){
        mensajeError= "no se puede generar codigo: main() no debe tener parametros";
        return false;
    }

    // Variables globales
    for (Nodo *p= arbol; p != NULL; p= p->sig){
        DefVar *dv= dynamic_cast<DefVar*>(p);
        if (!dv) continue;
        for (Nodo *v= dv->listaVar; v != NULL; v= v->sig){
            globales.insert(v->simbolo);
            datos << "v_" << v->simbolo << " DWORD 0    ; " << dv->tipo << " " << v->simbolo << "\n";
        }
    }

    // Funciones
    for (Nodo *p= arbol; p != NULL; p= p->sig){
        DefFunc *f= dynamic_cast<DefFunc*>(p);
        if (f) generaFuncion(f);
    }

    // Archivo final
    ofstream out(archivoAsm.c_str());
    if (!out){
        mensajeError= "no se pudo crear el archivo " + archivoAsm;
        return false;
    }

    out << "; ==========================================================\n"
        << "; Codigo generado por el compilador a partir de: " << archivoFuente << "\n"
        << "; Ensamblador: MASM x86 32 bits (ml.exe)\n"
        << "; ==========================================================\n\n"
        << ".386\n"
        << ".model flat, c\n"
        << "option casemap:none\n\n"
        << "includelib msvcrt.lib\n"
        << "includelib ucrt.lib\n"
        << "includelib vcruntime.lib\n"
        << "includelib legacy_stdio_definitions.lib\n\n"
        << "printf PROTO C :DWORD, :VARARG\n\n"
        << ".data\n"
        << "fmt_int    BYTE \"%d\",0\n"
        << "fmt_float  BYTE \"%g\",0\n"
        << "fmt_str    BYTE \"%s\",0\n"
        << "fmt_esp    BYTE \" \",0\n"
        << "fmt_nl     BYTE 10,0\n"
        << datos.str() << "\n"
        << ".code\n\n"
        << codigo.str()
        << "; Punto de entrada: la biblioteca de C llama a main, que llama a f_main\n"
        << "main PROC C\n"
        << "    push ebx\n"
        << "    push esi\n"
        << "    push edi\n"
        << "    call f_main\n"
        << "    pop edi\n"
        << "    pop esi\n"
        << "    pop ebx\n"
        << "    xor eax, eax\n"
        << "    ret\n"
        << "main ENDP\n\n"
        << "END\n";

    return true;
}

// ---------------------------------------------------------------------------
// Funciones
// ---------------------------------------------------------------------------
void Generador::generaFuncion(DefFunc *f){
    funcionActual= f->simbolo;
    locales.clear();

    // Parámetros: se metieron de izquierda a derecha
    int n= 0;
    for (Nodo *p= f->parametros; p != NULL; p= p->sig) n++;
    int i= 0;
    for (Nodo *p= f->parametros; p != NULL; p= p->sig, i++)
        locales[p->simbolo]= 8 + 4 * (n - 1 - i);

    // Variables locales (definiciones en el cuerpo de la función)
    int k= 0;
    for (Nodo *s= f->cuerpo; s != NULL; s= s->sig){
        DefVar *dv= dynamic_cast<DefVar*>(s);
        if (!dv) continue;
        for (Nodo *v= dv->listaVar; v != NULL; v= v->sig)
            locales[v->simbolo]= -4 * (++k);
    }

    codigo << "; ----------------------------------------------------------\n"
           << "; " << f->tipo << " " << f->simbolo << "(";
    i= 0;
    for (Nodo *p= f->parametros; p != NULL; p= p->sig, i++)
        codigo << (i ? ", " : "") << ((Parametro*)p)->tipo << " " << p->simbolo;
    codigo << ")\n"
           << "; ----------------------------------------------------------\n"
           << "f_" << f->simbolo << " PROC\n";

    emite("push ebp");
    emite("mov ebp, esp");
    if (k > 0){
        emite("sub esp, " + aTexto(4 * k) + "        ; " + aTexto(k) + " variable(s) local(es)");
        for (int j= 1; j <= k; j++) emite("mov dword ptr [ebp-" + aTexto(4 * j) + "], 0");
    }

    generaLista(f->cuerpo);

    etiqueta("f_" + f->simbolo + "_fin");
    emite("mov esp, ebp");
    emite("pop ebp");
    emite("ret");
    codigo << "f_" << f->simbolo << " ENDP\n\n";
}

// ---------------------------------------------------------------------------
// Sentencias
// ---------------------------------------------------------------------------
void Generador::generaLista(Nodo *lista){
    for (Nodo *s= lista; s != NULL; s= s->sig) generaSentencia(s);
}

void Generador::generaSentencia(Nodo *s){
    if (dynamic_cast<DefVar*>(s)) return;                  // ya se reservó espacio

    if (Asignacion *a= dynamic_cast<Asignacion*>(s)){
        comentario("linea " + aTexto(a->linea) + ": " + a->id->simbolo + " = ...");
        generaExpresion(a->expresion);
        emite("pop eax");
        emite("mov " + direccion(a->id->simbolo) + ", eax");
        return;
    }

    if (If *si= dynamic_cast<If*>(s)){
        string lSino= nuevaEtiqueta(), lFin= nuevaEtiqueta();
        comentario("linea " + aTexto(si->linea) + ": if");
        generaExpresion(si->condicion);
        emite("pop eax");
        emite("cmp eax, 0");
        emite("je " + lSino);
        generaLista(si->entonces);
        emite("jmp " + lFin);
        etiqueta(lSino);
        generaLista(si->sino);
        etiqueta(lFin);
        return;
    }

    if (While *w= dynamic_cast<While*>(s)){
        string lIni= nuevaEtiqueta(), lFin= nuevaEtiqueta();
        comentario("linea " + aTexto(w->linea) + ": while");
        etiqueta(lIni);
        generaExpresion(w->condicion);
        emite("pop eax");
        emite("cmp eax, 0");
        emite("je " + lFin);
        generaLista(w->cuerpo);
        emite("jmp " + lIni);
        etiqueta(lFin);
        return;
    }

    if (Regresa *r= dynamic_cast<Regresa*>(s)){
        comentario("linea " + aTexto(r->linea) + ": return");
        if (r->expresion){
            generaExpresion(r->expresion);
            emite("pop eax");                              // valor de retorno en eax
        }
        emite("jmp f_" + funcionActual + "_fin");
        return;
    }

    if (SentenciaLlamada *sl= dynamic_cast<SentenciaLlamada*>(s)){
        comentario("linea " + aTexto(sl->linea) + ": " + sl->llamada->simbolo + "(...)");
        generaLlamada(sl->llamada);
        if (sl->llamada->tipoDato != 'v') emite("add esp, 4            ; se descarta el resultado");
        return;
    }
}

// ---------------------------------------------------------------------------
// Expresiones: cada una deja su valor (32 bits) en el tope de la pila
// ---------------------------------------------------------------------------
void Generador::generaExpresion(Expresion *e){
    if (dynamic_cast<Entero*>(e)){
        emite("push " + e->simbolo);
    }
    else if (dynamic_cast<Real*>(e)){
        emite("push " + constanteFloat(e->simbolo));
    }
    else if (dynamic_cast<Cadena*>(e)){
        emite("push offset " + constanteCadena(e->simbolo));
    }
    else if (dynamic_cast<Identificador*>(e)){
        emite("push " + direccion(e->simbolo));
    }
    else if (dynamic_cast<Signo*>(e)){
        generaExpresion(e->izq);
        if (e->simbolo == "-"){
            if (e->tipoDato == 'f'){
                emite("fld dword ptr [esp]");
                emite("fchs");
                emite("fstp dword ptr [esp]");
            }
            else emite("neg dword ptr [esp]");
        }
    }
    else if (dynamic_cast<Not*>(e)){
        generaExpresion(e->izq);
        emite("pop eax");
        emite("cmp eax, 0");
        emite("sete al");
        emite("movzx eax, al");
        emite("push eax");
    }
    else if (OpBinaria *op= dynamic_cast<OpBinaria*>(e)){
        generaOpBinaria(op);
    }
    else if (LlamadaFunc *ll= dynamic_cast<LlamadaFunc*>(e)){
        generaLlamada(ll);
    }
}

void Generador::generaOpBinaria(OpBinaria *op){
    const string &s= op->simbolo;

    // && y || con evaluación en corto circuito
    if (op->categoria == OpBinaria::LOGICA){
        string lCorto= nuevaEtiqueta(), lFin= nuevaEtiqueta();
        bool esAnd= (s == "&&");
        generaExpresion(op->izq);
        emite("pop eax");
        emite("cmp eax, 0");
        emite(string(esAnd ? "je " : "jne ") + lCorto);
        generaExpresion(op->der);
        emite("pop eax");
        emite("cmp eax, 0");
        emite(string(esAnd ? "je " : "jne ") + lCorto);
        emite(string("push ") + (esAnd ? "1" : "0"));
        emite("jmp " + lFin);
        etiqueta(lCorto);
        emite(string("push ") + (esAnd ? "0" : "1"));
        etiqueta(lFin);
        return;
    }

    generaExpresion(op->izq);
    generaExpresion(op->der);
    bool esFloat= (op->izq->tipoDato == 'f');

    if (op->categoria == OpBinaria::ARITMETICA){
        if (esFloat){
            string ins= s == "+" ? "fadd" : s == "-" ? "fsub" : s == "*" ? "fmul" : "fdiv";
            emite("fld dword ptr [esp+4]");                // izquierdo
            emite(ins + " dword ptr [esp]");               // op derecho
            emite("add esp, 4");
            emite("fstp dword ptr [esp]");                 // resultado en el tope
        }
        else{
            emite("pop ebx");                              // derecho
            emite("pop eax");                              // izquierdo
            if (s == "+")      emite("add eax, ebx");
            else if (s == "-") emite("sub eax, ebx");
            else if (s == "*") emite("imul eax, ebx");
            else{
                emite("cdq");
                emite("idiv ebx");
            }
            emite("push eax");
        }
        return;
    }

    // Relacionales e igualdad: resultado 1 (verdadero) o 0 (falso)
    string cc;
    if (esFloat){                 // después de fcomp + sahf se usan las condiciones sin signo
        cc= s == "<" ? "b" : s == "<=" ? "be" : s == ">" ? "a" : s == ">=" ? "ae" : s == "==" ? "e" : "ne";
        emite("fld dword ptr [esp+4]");
        emite("fcomp dword ptr [esp]");
        emite("fnstsw ax");
        emite("sahf");
        emite("set" + cc + " al");
        emite("movzx eax, al");
        emite("add esp, 8");
        emite("push eax");
    }
    else{
        cc= s == "<" ? "l" : s == "<=" ? "le" : s == ">" ? "g" : s == ">=" ? "ge" : s == "==" ? "e" : "ne";
        emite("pop ebx");
        emite("pop eax");
        emite("cmp eax, ebx");
        emite("set" + cc + " al");
        emite("movzx eax, al");
        emite("push eax");
    }
}

void Generador::generaLlamada(LlamadaFunc *ll){
    if (ll->simbolo == "imprime"){                         // función predefinida
        generaImprime(ll);
        return;
    }

    int n= 0;
    for (Nodo *a= ll->argumentos; a != NULL; a= a->sig){
        generaExpresion((Expresion*)a);
        n++;
    }
    emite("call f_" + ll->simbolo);
    if (n > 0) emite("add esp, " + aTexto(4 * n) + "         ; saca los argumentos");
    if (ll->tipoDato != 'v') emite("push eax");
}

// imprime(a, b, ...): cada argumento con printf, separados por espacio y con salto de línea al final
void Generador::generaImprime(LlamadaFunc *ll){
    bool primero= true;
    for (Nodo *a= ll->argumentos; a != NULL; a= a->sig){
        if (!primero){
            emite("push offset fmt_esp");
            emite("call printf");
            emite("add esp, 4");
        }
        primero= false;

        generaExpresion((Expresion*)a);
        if (a->tipoDato == 'f'){                           // printf espera un double (8 bytes)
            emite("fld dword ptr [esp]");
            emite("add esp, 4");
            emite("sub esp, 8");
            emite("fstp qword ptr [esp]");
            emite("push offset fmt_float");
            emite("call printf");
            emite("add esp, 12");
        }
        else{
            emite(a->tipoDato == 's' ? "push offset fmt_str" : "push offset fmt_int");
            emite("call printf");
            emite("add esp, 8");
        }
    }
    emite("push offset fmt_nl");
    emite("call printf");
    emite("add esp, 4");
}
