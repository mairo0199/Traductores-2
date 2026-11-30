# Compilador — Traductores

Compilador escrito en **C++** para un subconjunto del lenguaje C. Recorre todas las fases de un traductor y termina generando código **ensamblador** que se puede ejecutar.

```
código fuente → léxico → sintáctico LR(1) → árbol sintáctico → semántico → ensamblador (MASM 32 bits / emu8086)
```

## Fases

| Fase | Archivos | Qué hace |
|---|---|---|
| Análisis léxico | `lexico.h/.cpp` | Agrupa el texto en tokens (identificadores, números, palabras reservadas, operadores), elimina espacios y comentarios, y reporta caracteres inválidos |
| Análisis sintáctico | `sintactico.h/.cpp`, `pila.h/.cpp`, `gramatica.h/.cpp` | Algoritmo LR(1) con pila; la tabla se lee de `compilador.lr` y los símbolos de `compilador.inf` |
| Árbol sintáctico | `arbol.h/.cpp` | Construye el árbol durante las reducciones del analizador |
| Análisis semántico | `tablaSimbolos.h/.cpp` | Tabla de símbolos; revisa variables no declaradas, tipos incompatibles, número de argumentos y tipo de `return` |
| Generación de código | `generador.h/.cpp`, `generador8086.h/.cpp` | Genera ensamblador MASM x86 de 32 bits o código para emu8086 (16 bits) |

`principal.cpp` une todas las fases.

## El lenguaje

- Tipos: `int`, `float`, `void`
- Sentencias: `if` / `else`, `while`, `return`, asignaciones y llamadas a funciones
- Funciones con parámetros, variables globales y locales
- Operadores aritméticos, relacionales y lógicos
- Comentarios `//` y `/* ... */`
- `imprime(...)` para mostrar texto y valores

```c
int doble(int n) {
    return n * 2;
}

void main() {
    int x, i;
    x = doble(21);
    imprime("El doble de 21 es", x);

    i = 1;
    while (i <= 5) {
        imprime("Vuelta", i);
        i = i + 1;
    }
}
```

## Requisitos

- Windows
- **Visual Studio 2022 Community** con la carga de trabajo de C++ (proporciona `cl.exe` y `ml.exe`/MASM). Los scripts esperan la ruta de instalación por omisión.
- Opcional: **Visual Studio Code**, para usar las tareas ya configuradas en `.vscode/tasks.json`
- Opcional: **emu8086**, para ejecutar el código de 16 bits

## Compilar

Desde la carpeta del proyecto:

```powershell
.\compilar.bat
```

Genera `build\Compilador.exe`. En VS Code también se puede usar `Ctrl+Shift+B`.

## Uso

```powershell
.\build\Compilador.exe [archivo_fuente] [-t] [-q] [-e] [-8086]
```

| Opción | Descripción |
|---|---|
| `archivo_fuente` | Programa a compilar (por omisión `prueba.txt`) |
| `-t` | Muestra la traza del analizador sintáctico paso a paso |
| `-q` | No muestra el árbol sintáctico |
| `-e` | Ensambla, enlaza y ejecuta el programa generado (MASM 32 bits) |
| `-8086` | Genera código para emu8086 (solo `int` de 16 bits) |

El ensamblador se escribe en `salida\<nombre>.asm` o `salida\<nombre>_8086.asm`.

### Ejemplos

```powershell
.\build\Compilador.exe prueba.txt            # árbol sintáctico y tabla de símbolos
.\build\Compilador.exe ejemplo.txt -q -e     # genera, ensambla y ejecuta
.\build\Compilador.exe errores.txt -q        # muestra los errores semánticos
.\build\Compilador.exe sintaxis.txt          # muestra un error sintáctico
.\build\Compilador.exe demo.txt -8086        # genera salida\demo_8086.asm para emu8086
```

## Programas de prueba

| Archivo | Contenido |
|---|---|
| `prueba.txt` | Programa correcto básico |
| `ejemplo.txt` | Factoriales, Fibonacci y flotantes |
| `enteros.txt` | Programa solo con enteros, para emu8086 |
| `demo.txt` | Ejemplo corto para la demostración en emu8086 |
| `comentarios.txt` | Comentarios de una y varias líneas |
| `errores.txt` | Programa con errores semánticos |
| `sintaxis.txt` | Programa con un error sintáctico |

## Ejecutar en emu8086

1. Genera el código: `.\build\Compilador.exe demo.txt -8086`
2. Abre emu8086 → **open** → `salida\demo_8086.asm`
3. Pulsa **emulate** y luego **run** (o **single step** para ver los registros y la pila instrucción por instrucción)

## Limitaciones

- El analizador sintáctico se detiene en el primer error.
- No se mezclan `int` y `float` en una misma expresión.
- emu8086 solo admite enteros de 16 bits (el 8086 no tiene unidad de punto flotante).
