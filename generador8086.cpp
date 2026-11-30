#include "generador8086.h"

#include <cstdlib>
#include <fstream>

Generador8086::Generador8086(): contEtiquetas(0), contConstantes(0){}

static string aTexto(int n){
    stringstream ss;
    ss << n;
    return ss.str();
}

string Generador8086::nuevaEtiqueta(){
    return "L" + aTexto(++contEtiquetas);
}

void Generador8086::emite(const string &instruccion){
    codigo << "    " << instruccion << "\n";
}

void Generador8086::comentario(const string &texto){
    codigo << "    ; " << texto << "\n";
}

void Generador8086::etiqueta(const string &nombre){
    codigo << nombre << ":\n";
}

// Los saltos condicionales del 8086 son cortos (±127 bytes): se salta sobre un jmp
void Generador8086::saltaSiCero(const string &destino){
    string l= nuevaEtiqueta();
    emite("cmp ax, 0");
    emite("jne " + l);
    emite("jmp " + destino);
    etiqueta(l);
}

void Generador8086::saltaSiNoCero(const string &destino){
    string l= nuevaEtiqueta();
    emite("cmp ax, 0");
    emite("je " + l);
    emite("jmp " + destino);
    etiqueta(l);
}

string Generador8086::direccion(const string &variable){
    map<string, int>::iterator it= locales.find(variable);
    if (it != locales.end()){
        int d= it->second;
        return string("word ptr [bp") + (d >= 0 ? "+" : "") + aTexto(d) + "]";
    }
    return globales[variable];
}

string Generador8086::constanteCadena(const string &lexema){
    string texto= lexema.substr(1, lexema.size() - 2);
    string nombre= "s" + aTexto(++contConstantes);

    datos << nombre << " db ";
    for (size_t i= 0; i < texto.size(); i++){
        unsigned char c= texto[i];
        if (c == '\\' && i + 1 < texto.size()){
            char sig= texto[i + 1];
            if (sig == 'n'){ datos << "13,"; c= 10; i++; }
            else if (sig == 't'){ c= 9; i++; }
            else if (sig == '\\'){ c= '\\'; i++; }
        }
        datos << (int)c << ",";
    }
    datos << "0    ; " << lexema << "\n";
    return nombre;
}

// ---------------------------------------------------------------------------
// Revisión previa: emu8086 no tiene float y los enteros son de 16 bits
// ---------------------------------------------------------------------------
static bool revisaExpr(Nodo *e, string &error);

static bool revisaLista(Nodo *lista, string &error);

static bool revisaExpr(Nodo *n, string &error){
    if (n == NULL) return true;
    Expresion *e= dynamic_cast<Expresion*>(n);
    if (e == NULL) return true;

    if (e->tipoDato == 'f'){
        error= "linea " + aTexto(e->linea) + ": emu8086 no soporta float (el 8086 no tiene FPU); usa solo int";
        return false;
    }
    if (dynamic_cast<Entero*>(e) && atol(e->simbolo.c_str()) > 32767){
        error= "linea " + aTexto(e->linea) + ": el entero " + e->simbolo + " no cabe en 16 bits (maximo 32767)";
        return false;
    }
    if (LlamadaFunc *ll= dynamic_cast<LlamadaFunc*>(e)){
        for (Nodo *a= ll->argumentos; a != NULL; a= a->sig)
            if (!revisaExpr(a, error)) return false;
    }
    return revisaExpr(e->izq, error) && revisaExpr(e->der, error);
}

static bool revisaLista(Nodo *lista, string &error){
    for (Nodo *s= lista; s != NULL; s= s->sig){
        if (DefVar *dv= dynamic_cast<DefVar*>(s)){
            if (dv->tipo == "float"){
                error= "linea " + aTexto(dv->linea) + ": emu8086 no soporta variables float; usa solo int";
                return false;
            }
        }
        else if (DefFunc *f= dynamic_cast<DefFunc*>(s)){
            if (f->tipo == "float"){
                error= "linea " + aTexto(f->linea) + ": la funcion " + f->simbolo + " es float; emu8086 solo soporta int";
                return false;
            }
            for (Nodo *p= f->parametros; p != NULL; p= p->sig)
                if (((Parametro*)p)->tipo == "float"){
                    error= "linea " + aTexto(p->linea) + ": el parametro " + p->simbolo + " es float; emu8086 solo soporta int";
                    return false;
                }
            if (!revisaLista(f->cuerpo, error)) return false;
        }
        else if (Asignacion *a= dynamic_cast<Asignacion*>(s)){
            if (!revisaExpr(a->expresion, error)) return false;
        }
        else if (If *si= dynamic_cast<If*>(s)){
            if (!revisaExpr(si->condicion, error) || !revisaLista(si->entonces, error) || !revisaLista(si->sino, error)) return false;
        }
        else if (While *w= dynamic_cast<While*>(s)){
            if (!revisaExpr(w->condicion, error) || !revisaLista(w->cuerpo, error)) return false;
        }
        else if (Regresa *r= dynamic_cast<Regresa*>(s)){
            if (!revisaExpr(r->expresion, error)) return false;
        }
        else if (SentenciaLlamada *sl= dynamic_cast<SentenciaLlamada*>(s)){
            if (!revisaExpr(sl->llamada, error)) return false;
        }
    }
    return true;
}

bool Generador8086::revisaSoportado(Nodo *arbol){
    string error;
    if (!revisaLista(arbol, error)){
        mensajeError= error;
        return false;
    }
    return true;
}

// ---------------------------------------------------------------------------
// Programa
// ---------------------------------------------------------------------------
bool Generador8086::genera(Nodo *arbol, const string &archivoAsm, const string &archivoFuente){
    mensajeError= "";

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
    if (!revisaSoportado(arbol)) return false;

    // Nombres únicos (emu8086 no distingue mayúsculas de minúsculas)
    int n= 0;
    for (Nodo *p= arbol; p != NULL; p= p->sig){
        if (DefVar *dv= dynamic_cast<DefVar*>(p)){
            for (Nodo *v= dv->listaVar; v != NULL; v= v->sig){
                string et= "g" + aTexto(++n) + "_" + v->simbolo;
                globales[v->simbolo]= et;
                datos << et << " dw 0    ; int " << v->simbolo << "\n";
            }
        }
        else if (DefFunc *f= dynamic_cast<DefFunc*>(p)){
            funciones[f->simbolo]= "fn" + aTexto(++n) + "_" + f->simbolo;
        }
    }

    for (Nodo *p= arbol; p != NULL; p= p->sig)
        if (DefFunc *f= dynamic_cast<DefFunc*>(p)) generaFuncion(f);

    ofstream out(archivoAsm.c_str());
    if (!out){
        mensajeError= "no se pudo crear el archivo " + archivoAsm;
        return false;
    }

    out << "; ==========================================================\n"
        << "; Codigo generado por el compilador a partir de: " << archivoFuente << "\n"
        << "; Para emu8086 (8086, 16 bits, DOS). Enteros de -32768 a 32767.\n"
        << "; Abrir en emu8086 y pulsar 'emulate' y luego 'run'.\n"
        << "; ==========================================================\n\n"
        << ".model small\n"
        << ".stack 400h\n\n"
        << ".data\n"
        << datos.str() << "\n"
        << ".code\n\n"
        << "; Punto de entrada: prepara DS, llama a main() y regresa a DOS\n"
        << "inicio proc\n"
        << "    mov ax, @data\n"
        << "    mov ds, ax\n"
        << "    call " << funciones["main"] << "\n"
        << "    mov ah, 4Ch\n"
        << "    int 21h\n"
        << "inicio endp\n\n"
        << codigo.str()
        << "; ----------------------------------------------------------\n"
        << "; Rutinas de apoyo para imprime()\n"
        << "; ----------------------------------------------------------\n\n"
        << "; Imprime el entero con signo que esta en AX\n"
        << "rt_imprime_num proc\n"
        << "    push ax\n"
        << "    push bx\n"
        << "    push cx\n"
        << "    push dx\n"
        << "    cmp ax, 0\n"
        << "    jge rt_num_positivo\n"
        << "    push ax\n"
        << "    mov dl, '-'\n"
        << "    mov ah, 02h\n"
        << "    int 21h\n"
        << "    pop ax\n"
        << "    neg ax\n"
        << "rt_num_positivo:\n"
        << "    mov bx, 10\n"
        << "    xor cx, cx\n"
        << "rt_num_dividir:\n"
        << "    xor dx, dx\n"
        << "    div bx\n"
        << "    push dx\n"
        << "    inc cx\n"
        << "    cmp ax, 0\n"
        << "    jne rt_num_dividir\n"
        << "rt_num_escribir:\n"
        << "    pop dx\n"
        << "    add dl, '0'\n"
        << "    mov ah, 02h\n"
        << "    int 21h\n"
        << "    loop rt_num_escribir\n"
        << "    pop dx\n"
        << "    pop cx\n"
        << "    pop bx\n"
        << "    pop ax\n"
        << "    ret\n"
        << "rt_imprime_num endp\n\n"
        << "; Imprime la cadena terminada en 0 a la que apunta SI\n"
        << "rt_imprime_cad proc\n"
        << "    push ax\n"
        << "    push dx\n"
        << "    push si\n"
        << "rt_cad_ciclo:\n"
        << "    mov dl, [si]\n"
        << "    cmp dl, 0\n"
        << "    je rt_cad_fin\n"
        << "    mov ah, 02h\n"
        << "    int 21h\n"
        << "    inc si\n"
        << "    jmp rt_cad_ciclo\n"
        << "rt_cad_fin:\n"
        << "    pop si\n"
        << "    pop dx\n"
        << "    pop ax\n"
        << "    ret\n"
        << "rt_imprime_cad endp\n\n"
        << "; Imprime el caracter que esta en DL\n"
        << "rt_imprime_car proc\n"
        << "    push ax\n"
        << "    mov ah, 02h\n"
        << "    int 21h\n"
        << "    pop ax\n"
        << "    ret\n"
        << "rt_imprime_car endp\n\n"
        << "end inicio\n";

    return true;
}

// ---------------------------------------------------------------------------
// Funciones
// ---------------------------------------------------------------------------
void Generador8086::generaFuncion(DefFunc *f){
    funcionActual= f->simbolo;
    locales.clear();

    int n= 0;
    for (Nodo *p= f->parametros; p != NULL; p= p->sig) n++;
    int i= 0;
    for (Nodo *p= f->parametros; p != NULL; p= p->sig, i++)
        locales[p->simbolo]= 4 + 2 * (n - 1 - i);

    int k= 0;
    for (Nodo *s= f->cuerpo; s != NULL; s= s->sig){
        DefVar *dv= dynamic_cast<DefVar*>(s);
        if (!dv) continue;
        for (Nodo *v= dv->listaVar; v != NULL; v= v->sig)
            locales[v->simbolo]= -2 * (++k);
    }

    string nombre= funciones[f->simbolo];
    codigo << "; ----------------------------------------------------------\n"
           << "; " << f->tipo << " " << f->simbolo << "(";
    i= 0;
    for (Nodo *p= f->parametros; p != NULL; p= p->sig, i++)
        codigo << (i ? ", " : "") << "int " << p->simbolo;
    codigo << ")\n"
           << "; ----------------------------------------------------------\n"
           << nombre << " proc\n";

    emite("push bp");
    emite("mov bp, sp");
    if (k > 0){
        emite("sub sp, " + aTexto(2 * k) + "        ; " + aTexto(k) + " variable(s) local(es)");
        for (int j= 1; j <= k; j++) emite("mov word ptr [bp-" + aTexto(2 * j) + "], 0");
    }

    generaLista(f->cuerpo);

    etiqueta(nombre + "_fin");
    emite("mov sp, bp");
    emite("pop bp");
    emite("ret");
    codigo << nombre << " endp\n\n";
}

// ---------------------------------------------------------------------------
// Sentencias
// ---------------------------------------------------------------------------
void Generador8086::generaLista(Nodo *lista){
    for (Nodo *s= lista; s != NULL; s= s->sig) generaSentencia(s);
}

void Generador8086::generaSentencia(Nodo *s){
    if (dynamic_cast<DefVar*>(s)) return;

    if (Asignacion *a= dynamic_cast<Asignacion*>(s)){
        comentario("linea " + aTexto(a->linea) + ": " + a->id->simbolo + " = ...");
        generaExpresion(a->expresion);
        emite("pop ax");
        emite("mov " + direccion(a->id->simbolo) + ", ax");
        return;
    }

    if (If *si= dynamic_cast<If*>(s)){
        string lSino= nuevaEtiqueta(), lFin= nuevaEtiqueta();
        comentario("linea " + aTexto(si->linea) + ": if");
        generaExpresion(si->condicion);
        emite("pop ax");
        saltaSiCero(lSino);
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
        emite("pop ax");
        saltaSiCero(lFin);
        generaLista(w->cuerpo);
        emite("jmp " + lIni);
        etiqueta(lFin);
        return;
    }

    if (Regresa *r= dynamic_cast<Regresa*>(s)){
        comentario("linea " + aTexto(r->linea) + ": return");
        if (r->expresion){
            generaExpresion(r->expresion);
            emite("pop ax");
        }
        emite("jmp " + funciones[funcionActual] + "_fin");
        return;
    }

    if (SentenciaLlamada *sl= dynamic_cast<SentenciaLlamada*>(s)){
        comentario("linea " + aTexto(sl->linea) + ": " + sl->llamada->simbolo + "(...)");
        generaLlamada(sl->llamada);
        if (sl->llamada->tipoDato != 'v') emite("add sp, 2            ; se descarta el resultado");
        return;
    }
}

// ---------------------------------------------------------------------------
// Expresiones: cada una deja su valor (16 bits) en el tope de la pila
// ---------------------------------------------------------------------------
void Generador8086::generaExpresion(Expresion *e){
    if (dynamic_cast<Entero*>(e)){
        emite("mov ax, " + e->simbolo);
        emite("push ax");
    }
    else if (dynamic_cast<Cadena*>(e)){
        emite("mov ax, offset " + constanteCadena(e->simbolo));
        emite("push ax");
    }
    else if (dynamic_cast<Identificador*>(e)){
        emite("push " + direccion(e->simbolo));
    }
    else if (dynamic_cast<Signo*>(e)){
        generaExpresion(e->izq);
        if (e->simbolo == "-"){
            emite("pop ax");
            emite("neg ax");
            emite("push ax");
        }
    }
    else if (dynamic_cast<Not*>(e)){
        string l= nuevaEtiqueta();
        generaExpresion(e->izq);
        emite("pop bx");
        emite("mov ax, 1");
        emite("cmp bx, 0");
        emite("je " + l);
        emite("mov ax, 0");
        etiqueta(l);
        emite("push ax");
    }
    else if (OpBinaria *op= dynamic_cast<OpBinaria*>(e)){
        generaOpBinaria(op);
    }
    else if (LlamadaFunc *ll= dynamic_cast<LlamadaFunc*>(e)){
        generaLlamada(ll);
    }
}

void Generador8086::generaOpBinaria(OpBinaria *op){
    const string &s= op->simbolo;

    if (op->categoria == OpBinaria::LOGICA){
        string lCorto= nuevaEtiqueta(), lFin= nuevaEtiqueta();
        bool esAnd= (s == "&&");
        generaExpresion(op->izq);
        emite("pop ax");
        if (esAnd) saltaSiCero(lCorto); else saltaSiNoCero(lCorto);
        generaExpresion(op->der);
        emite("pop ax");
        if (esAnd) saltaSiCero(lCorto); else saltaSiNoCero(lCorto);
        emite(string("mov ax, ") + (esAnd ? "1" : "0"));
        emite("jmp " + lFin);
        etiqueta(lCorto);
        emite(string("mov ax, ") + (esAnd ? "0" : "1"));
        etiqueta(lFin);
        emite("push ax");
        return;
    }

    generaExpresion(op->izq);
    generaExpresion(op->der);
    emite("pop bx");                                       // derecho
    emite("pop ax");                                       // izquierdo

    if (op->categoria == OpBinaria::ARITMETICA){
        if (s == "+")      emite("add ax, bx");
        else if (s == "-") emite("sub ax, bx");
        else if (s == "*") emite("imul bx                ; dx:ax = ax * bx");
        else{
            emite("cwd                    ; extiende el signo de ax a dx");
            emite("idiv bx                ; ax = dx:ax / bx");
        }
        emite("push ax");
        return;
    }

    // Relacionales e igualdad: 1 si es verdadero, 0 si es falso
    string salto= s == "<" ? "jl" : s == "<=" ? "jle" : s == ">" ? "jg" : s == ">=" ? "jge" : s == "==" ? "je" : "jne";
    string l= nuevaEtiqueta();
    emite("cmp ax, bx");
    emite("mov ax, 1               ; mov no altera las banderas");
    emite(salto + " " + l);
    emite("mov ax, 0");
    etiqueta(l);
    emite("push ax");
}

void Generador8086::generaLlamada(LlamadaFunc *ll){
    if (ll->simbolo == "imprime"){
        generaImprime(ll);
        return;
    }

    int n= 0;
    for (Nodo *a= ll->argumentos; a != NULL; a= a->sig){
        generaExpresion((Expresion*)a);
        n++;
    }
    emite("call " + funciones[ll->simbolo]);
    if (n > 0) emite("add sp, " + aTexto(2 * n) + "            ; saca los argumentos");
    if (ll->tipoDato != 'v') emite("push ax");
}

void Generador8086::generaImprime(LlamadaFunc *ll){
    bool primero= true;
    for (Nodo *a= ll->argumentos; a != NULL; a= a->sig){
        if (!primero){
            emite("mov dl, ' '");
            emite("call rt_imprime_car");
        }
        primero= false;

        generaExpresion((Expresion*)a);
        if (a->tipoDato == 's'){
            emite("pop si");
            emite("call rt_imprime_cad");
        }
        else{
            emite("pop ax");
            emite("call rt_imprime_num");
        }
    }
    emite("mov dl, 13");
    emite("call rt_imprime_car");
    emite("mov dl, 10");
    emite("call rt_imprime_car");
}
