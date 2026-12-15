# Configura los ejecutables de analisis, interfaz y pruebas de LP.
cmake_minimum_required(VERSION 3.20)

project(Compiladores VERSION 2.4.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# En MinGW, enlazar el runtime de C++ con los ejecutables distribuidos.
if (WIN32 AND MINGW)
    add_link_options(-static-libgcc -static-libstdc++)
    # Copia automatica de libwinpthread-1.dll al directorio de salida para evitar errores de DLL faltante
    get_filename_component(MINGW_BIN_DIR ${CMAKE_CXX_COMPILER} DIRECTORY)
    find_file(WINPTHREAD_DLL "libwinpthread-1.dll" PATHS ${MINGW_BIN_DIR})
    if (WINPTHREAD_DLL)
        file(COPY "${WINPTHREAD_DLL}" DESTINATION "${CMAKE_BINARY_DIR}")
    endif()
endif()

add_library(lp_semantica STATIC
        src/SemanticAnalyzer.cpp
        src/semantica/S01_ambito_visible.cpp
        src/semantica/S02_declaraciones.cpp
        src/semantica/S03_asignacion.cpp
        src/semantica/S04_aritmetica.cpp
        src/semantica/S05_logica.cpp
        src/semantica/S06_comparaciones.cpp
        src/semantica/S07_condiciones.cpp
        src/semantica/S08_indices.cpp
        src/semantica/S09_llamadas.cpp
        src/semantica/S10_retorno.cpp
)

# 1. Aplicacion principal con interfaz visual (Windows WinAPI con 6 Pestanas y Ejecucion)
if (WIN32)
    enable_language(RC)
    add_executable(Compiladores WIN32
            src/main.cpp
            src/Token.cpp
            src/Lexer.cpp
            src/SymbolTable.cpp
            src/FileConverter.cpp
            src/ErrorHandler.cpp
            src/AST.cpp
            src/ASTGraph.cpp
            src/ASTGraphView.cpp
            src/Parser.cpp
            src/Interpreter.cpp
            res/resource.rc
    )
    target_link_libraries(Compiladores lp_semantica comctl32 comdlg32 ole32 gdi32)
endif()

# 2. Aplicacion de linea de comandos CLI (Multiplataforma: Linux / Docker / Windows)
add_executable(compilador_lp
        src/cli_main.cpp
        src/Token.cpp
        src/Lexer.cpp
        src/SymbolTable.cpp
        src/FileConverter.cpp
        src/ErrorHandler.cpp
        src/AST.cpp
        src/ASTGraph.cpp
        src/Parser.cpp
        src/Interpreter.cpp
)
target_link_libraries(compilador_lp lp_semantica)

# 3. Suite de pruebas unitarias del Analizador Lexico
add_executable(test_lexer
        tests/test_lexer.cpp
        src/Token.cpp
        src/Lexer.cpp
        src/SymbolTable.cpp
        src/ErrorHandler.cpp
)

# 4. Suite de pruebas unitarias del Analizador Sintactico e Interprete
add_executable(test_parser
        tests/test_parser.cpp
        src/Token.cpp
        src/Lexer.cpp
        src/SymbolTable.cpp
        src/ErrorHandler.cpp
        src/AST.cpp
        src/ASTGraph.cpp
        src/Parser.cpp
        src/Interpreter.cpp
)

add_executable(test_semantic
        tests/test_semantic.cpp
        src/Token.cpp
        src/Lexer.cpp
        src/SymbolTable.cpp
        src/AST.cpp
        src/Parser.cpp
        src/Interpreter.cpp
)
target_link_libraries(test_semantic lp_semantica)

# Las comprobaciones assert de las pruebas deben ejecutarse tambien en Release.
if (MSVC)
    target_compile_options(test_lexer PRIVATE /UNDEBUG)
    target_compile_options(test_parser PRIVATE /UNDEBUG)
    target_compile_options(test_semantic PRIVATE /UNDEBUG)
else()
    target_compile_options(test_lexer PRIVATE -UNDEBUG)
    target_compile_options(test_parser PRIVATE -UNDEBUG)
    target_compile_options(test_semantic PRIVATE -UNDEBUG)
endif()

enable_testing()
add_test(NAME lexer COMMAND test_lexer)
add_test(NAME parser COMMAND test_parser)
add_test(NAME semantic COMMAND test_semantic "${CMAKE_CURRENT_SOURCE_DIR}/tests/semantica")
