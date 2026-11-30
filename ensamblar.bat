@echo off
rem Ensambla (ml.exe), enlaza (link.exe) y ejecuta un archivo .asm de MASM x86 32 bits.
rem Uso:  ensamblar.bat salida\programa.asm

setlocal
if "%~1"=="" (
    echo Uso: ensamblar.bat archivo.asm
    exit /b 1
)

set "ASM=%~f1"
set "DIR=%~dp1"
set "NOMBRE=%~n1"

call "C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars32.bat" >nul 2>&1

where ml >nul 2>&1
if errorlevel 1 (
    echo ERROR: no se encontro ml.exe ^(MASM de 32 bits^) de Visual Studio 2022.
    exit /b 1
)

ml /nologo /c /coff /Fo"%DIR%%NOMBRE%.obj" "%ASM%" >"%DIR%%NOMBRE%.log"
if errorlevel 1 (
    type "%DIR%%NOMBRE%.log"
    echo *** Error al ensamblar ***
    exit /b 1
)

link /nologo /subsystem:console /out:"%DIR%%NOMBRE%.exe" "%DIR%%NOMBRE%.obj" >>"%DIR%%NOMBRE%.log"
if errorlevel 1 (
    type "%DIR%%NOMBRE%.log"
    echo *** Error al enlazar ***
    exit /b 1
)

echo Ejecutable: %DIR%%NOMBRE%.exe
echo ----------------------------------------------------------
"%DIR%%NOMBRE%.exe"
echo ----------------------------------------------------------
echo El programa termino.
