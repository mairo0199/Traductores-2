@echo off
rem Compila el compilador (lexico + sintactico + arbol + semantico) con el compilador de Visual Studio 2022 (cl)
rem No hace falta abrir la "Developer Command Prompt": este script carga el entorno.

cd /d "%~dp0"

call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat" >nul 2>&1

where cl >nul 2>&1
if errorlevel 1 (
    echo ERROR: no se encontro el compilador cl de Visual Studio 2022.
    exit /b 1
)

if not exist build mkdir build

cl /nologo /utf-8 /EHsc /Zi /Od lexico.cpp pila.cpp gramatica.cpp tablaSimbolos.cpp arbol.cpp sintactico.cpp generador.cpp generador8086.cpp principal.cpp /Fe:build\Compilador.exe /Fo:build\ /Fd:build\
if errorlevel 1 (
    echo.
    echo *** La compilacion fallo ***
    exit /b 1
)

echo.
echo Compilacion correcta: build\Compilador.exe
