@echo off
chcp 65001 > nul
echo ========================================================
echo  Compilando compilador_lp.exe (Version Consola / CLI)
echo ========================================================

set MINGW_BIN=C:\Users\User\AppData\Local\Programs\CLion\bin\mingw\bin
if exist "%MINGW_BIN%" set PATH=%MINGW_BIN%;%PATH%

g++ -std=c++20 -O3 ^
    src/cli_main.cpp ^
    src/Token.cpp ^
    src/Lexer.cpp ^
    src/SymbolTable.cpp ^
    src/FileConverter.cpp ^
    src/ErrorHandler.cpp ^
    src/AST.cpp ^
    src/ASTGraph.cpp ^
    src/Parser.cpp ^
    src/SemanticAnalyzer.cpp ^
    src/semantica/S01_ambito_visible.cpp ^
    src/semantica/S02_declaraciones.cpp ^
    src/semantica/S03_asignacion.cpp ^
    src/semantica/S04_aritmetica.cpp ^
    src/semantica/S05_logica.cpp ^
    src/semantica/S06_comparaciones.cpp ^
    src/semantica/S07_condiciones.cpp ^
    src/semantica/S08_indices.cpp ^
    src/semantica/S09_llamadas.cpp ^
    src/semantica/S10_retorno.cpp ^
    src/Interpreter.cpp ^
    -I src ^
    -static-libgcc -static-libstdc++ ^
    -o compilador_lp.exe

if %ERRORLEVEL% equ 0 (
    echo.
    echo [EXITO] compilador_lp.exe generado correctamente.
    echo.
    echo Probando con input/ejemplo.lp:
    compilador_lp.exe input/ejemplo.lp
) else (
    echo.
    echo [ERROR] La compilacion fallo.
)
