// Ejecuta el flujo de lectura, analisis y reportes desde la consola.
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cstdlib>
#include <iomanip>
#include <filesystem>

#include "Lexer.h"
#include "Token.h"
#include "SymbolTable.h"
#include "ErrorHandler.h"
#include "FileConverter.h"
#include "AST.h"
#include "ASTGraph.h"
#include "Parser.h"
#include "SemanticAnalyzer.h"
#include "Interpreter.h"

using namespace std;

/* Muestra el banner e icono del compilador LP en la consola */
void mostrarBanner() {
    cout << "\033[1;36m";
    cout << R"(
    ===================================================================
      _____                      _ _           _                     _     ____  
     / ____|                    (_) |         | |                   | |   |  _ \
    | |     ___  _ __ ___  _ __  _| | __ _  __| | ___  _ __ ___  ___| |   | |_) |
    | |    / _ \| '_ ` _ \| '_ \| | |/ _` |/ _` |/ _ \| '__/ _ \/ __| |   |  __/ 
    | |___| (_) | | | | | | |_) | | | (_| | (_| | (_) | | |  __/\__ \ |___| |    
     \_____\___/|_| |_| |_| .__/|_|_|\__,_|\__,_|\___/|_|  \___||___/_____|_|    
                          | |                                                    
                          |_|       [ Lenguaje de Programacion - C++20 ]         
    ===================================================================
    )" << "\033[0m" << endl;
    cout << "\033[1;32m    [< / >] Lexico, Sintactico (Descenso Recursivo), AST e Interprete LP\033[0m" << endl;
    cout << "    -------------------------------------------------------------------\n" << endl;
}

/* Guarda un archivo en disco asegurando creacion basica */
bool guardarReporte(const string& ruta, const string& contenido) {
    ofstream f(ruta, ios::binary);
    if (f) {
        f << contenido;
        f.close();
        if (!f) {
            cerr << "[ERROR] No se pudo completar el reporte: " << ruta << endl;
            return false;
        }
        cout << "\033[1;32m  [OK] Exportado: \033[0m" << ruta << endl;
        return true;
    } else {
        cerr << "\033[1;31m  [ERROR] No se pudo guardar: \033[0m" << ruta << endl;
        return false;
    }
}

int main(int argc, char* argv[]) {
    mostrarBanner();

    string rutaArchivo = "";
    bool modoPruebas = false;
    bool soloAnalisis = false;
    GramaticaLP gramatica = GramaticaLP::Documento;

    for (int i = 1; i < argc; ++i) {
        string arg = argv[i];
        if (arg == "--test" || arg == "-t") {
            modoPruebas = true;
        } else if (arg == "--no-run") {
            soloAnalisis = true;
        } else if (arg == "--extendido") {
            gramatica = GramaticaLP::Extendida;
        } else if (arg == "--help" || arg == "-h") {
            cout << "Uso: compilador_lp [opciones] [archivo_fuente]\n" << endl;
            cout << "Opciones:" << endl;
            cout << "  -h, --help    Muestra esta ayuda" << endl;
            cout << "  -t, --test    Ejecuta las pruebas unitarias incorporadas" << endl;
            cout << "  --no-run      Ejecuta el analisis lexico, sintactico y semantico" << endl;
            cout << "  --extendido   Admite las extensiones de las entregas previas" << endl;
            cout << "\nFormatos soportados: .lp, .txt (.docx y .pdf en Windows)" << endl;
            cout << "Por defecto procesa 'input/ejemplo.lp' si no se especifica archivo.\n" << endl;
            return 0;
        } else if (!arg.empty() && arg[0] != '-' && rutaArchivo.empty()) {
            rutaArchivo = arg;
        } else {
            cerr << "[ERROR] Argumento inesperado: " << arg << ". Consulte --help.\n";
            return 1;
        }
    }

    if (modoPruebas) {
        cout << "\033[1;33m[*] Ejecutando suite de pruebas unitarias integradas...\033[0m\n" << endl;
        string codigoPrueba =
            "int doble(int x) {\n"
            "    return x * 2;\n"
            "}\n"
            "main() {\n"
            "    int edad, resultado;\n"
            "    edad = 20;\n"
            "    resultado = func doble(edad);\n"
            "    println(\"Edad:\", edad, \"Doble:\", resultado);\n"
            "}";

        Lexer lex(codigoPrueba);
        lex.analizar();

        Parser parser(lex.getTokens(), gramatica);
        auto ast = parser.parsear();

        SemanticAnalyzer semantica;
        if (lex.getErrores().empty() && parser.esAceptado() && semantica.analizar(*ast)) {
            cout << "\033[1;32m[PASS] Analisis lexico, sintactico y semantico superado.\033[0m" << endl;
            Interpreter interp(ast);
            if (interp.ejecutar()) {
                cout << "\033[1;32m[PASS] Interprete ejecuto el programa correctamente:\033[0m" << endl;
                cout << interp.getSalida() << endl;
                return 0;
            }
        }
        cerr << "\033[1;31m[FAIL] Fallo en la prueba unitaria.\033[0m" << endl;
        return 1;
    }

    /* Si no se paso ningun archivo, buscar input/ejemplo.lp o usar codigo por defecto */
    string fuente = "";
    if (rutaArchivo.empty()) {
        ifstream fCheck("input/ejemplo.lp");
        if (fCheck.good()) {
            rutaArchivo = "input/ejemplo.lp";
            cout << "[INFO] Ningun archivo especificado. Usando archivo por defecto: " << rutaArchivo << "\n" << endl;
        } else {
            cout << "[INFO] Usando programa fuente de ejemplo oficial integrado:\n" << endl;
            fuente =
                "main() {\n"
                "    int edad;\n"
                "    float promedio;\n"
                "    edad = 20;\n"
                "    promedio = 15.5;\n"
                "    if (edad >= 18 && edad <= 60) {\n"
                "        println(\"Edad valida:\", edad);\n"
                "    }\n"
                "    println(\"Promedio:\", promedio);\n"
                "    return 0;\n"
                "}";
        }
    }

    if (!rutaArchivo.empty()) {
        cout << "[*] Validando archivo de entrada: " << rutaArchivo << "..." << endl;
        DiagnosticoEntrada diagArchivo = ErrorHandler::validarArchivo(rutaArchivo);
        if (!diagArchivo.esValido) {
            cerr << "\n\033[1;31m[ERROR DE ENTRADA]: " << diagArchivo.titulo << "\033[0m" << endl;
            cerr << diagArchivo.mensaje << "\n" << endl;
            cerr << "\033[1;33mSugerencia: " << diagArchivo.sugerencia << "\033[0m\n" << endl;
            return 1;
        }

        fuente = FileConverter::leer(rutaArchivo);
        if (fuente.empty()) {
            cerr << "\033[1;31m[ERROR]: No se pudo leer el contenido del archivo.\033[0m" << endl;
            cerr << FileConverter::ultimoError() << endl;
            return 1;
        }
    }

    /* Validar codigo fuente para prevenir valores muertos o vacios */
    DiagnosticoEntrada diagCodigo = ErrorHandler::validarCodigoFuente(fuente);
    if (!diagCodigo.esValido) {
        cerr << "\n\033[1;31m[ERROR EN CODIGO]: " << diagCodigo.titulo << "\033[0m" << endl;
        cerr << diagCodigo.mensaje << "\n" << endl;
        cerr << "\033[1;33mSugerencia: " << diagCodigo.sugerencia << "\033[0m\n" << endl;
        return 1;
    }

    cout << "\033[1;32m[OK] Entrada validada. Iniciando analisis lexico y sintactico...\033[0m\n" << endl;

    Lexer lexer(fuente);
    lexer.analizar();

    const auto& tokens  = lexer.getTokens();
    const auto& tabla   = lexer.getTabla();
    const auto& errores = lexer.getErrores();

    string strTokens  = ErrorHandler::generarReporteTokens(tokens, lexer.getSalidaPorLineas());
    string strTabla   = ErrorHandler::generarReporteTablaSimbolos(tabla);

    /* Mostrar secuencia de tokens en consola */
    cout << "\033[1;36m" << strTokens << "\033[0m" << endl;
    cout << "\033[1;33m" << strTabla << "\033[0m" << endl;

    /* Ejecutar Analisis Sintactico por Descenso Recursivo */
    cout << "\033[1;35m[*] Ejecutando Analizador Sintactico (Parser) y construyendo AST...\033[0m\n" << endl;
    Parser parser(tokens, gramatica);
    auto ast = parser.parsear();
    bool sintaxisValida = parser.esAceptado();
    const auto& errSintacticos = parser.getErrores();
    SemanticAnalyzer semantica;
    const bool programaAceptado = errores.empty() && sintaxisValida && semantica.analizar(*ast);

    string strAST = ast ? ast->toTreeString() : "(AST no disponible debido a errores sintacticos criticos)\r\n";
    string strSVG = ASTGraph::fromProgram(ast).toSVG();
    string strSintactico = ErrorHandler::generarReporteSintactico(sintaxisValida, errSintacticos);
    string strDiagCompleto = ErrorHandler::generarReporteDiagnosticoCompleto(errores, sintaxisValida, errSintacticos);
    const string strSemantica = semantica.reporteDiagnostico();
    strDiagCompleto += strSemantica;
    strDiagCompleto.insert(0, gramatica == GramaticaLP::Documento ? "Gramatica: documento LP\r\n" :
                                                             "Gramatica: extendida\r\n");

    /* Mostrar Arbol Sintactico (AST) en consola */
    cout << "\033[1;32m" << strAST << "\033[0m" << endl;

    /* Mostrar Diagnostico Sintactico */
    if (sintaxisValida && errores.empty()) {
        cout << "[OK] Analisis lexico y sintactico superado.\n" << strSemantica << endl;
        cout << (programaAceptado ? "[OK] PROGRAMA ACEPTADO" : "[ERROR] PROGRAMA RECHAZADO") << endl;
    } else {
        cout << "\033[1;31m[ERROR] PROGRAMA RECHAZADO: Se detectaron fallas estructurales.\033[0m\n" << endl;
        cout << "\033[1;31m" << strSintactico << "\033[0m" << endl;
    }

    string strEjecucion = "Ejecucion omitida: el programa tiene errores de analisis.\n";
    bool ejecucionCorrecta = true;
    if (programaAceptado && soloAnalisis) {
        strEjecucion = "Ejecucion omitida: se solicito --no-run.\n";
    } else if (programaAceptado) {
        cout << "\033[1;36m===================================================================" << endl;
        cout << " EJECUCION EN TIEMPO REAL (INTERPRETE DEL LENGUAJE LP)" << endl;
        cout << "===================================================================\033[0m\n" << endl;

        Interpreter interprete(ast);
        bool exitoExec = interprete.ejecutar();
        ejecucionCorrecta = exitoExec;
        strEjecucion = interprete.getReporteEjecucion();

        cout << "\033[1;32m[SALIDA POR CONSOLA]:\033[0m" << endl;
        string salidaPura = interprete.getSalida();
        if (salidaPura.empty()) {
            cout << "(Sin llamadas a println)\n" << endl;
        } else {
            cout << salidaPura << endl;
        }

        if (exitoExec) {
            cout << "\033[1;32m[OK] Fin de ejecucion exitoso (Retorno: " << interprete.getCodigoRetorno()
                 << ", Tiempo: " << fixed << setprecision(3) << interprete.getTiempoMs() << " ms)\033[0m\n" << endl;
        } else {
            cerr << "\033[1;31m[!] Errores en tiempo de ejecucion detectados:\033[0m" << endl;
            for (const auto& err : interprete.getErrores()) {
                cerr << "  * " << err << endl;
            }
            cout << endl;
        }
    }

    /* Guardar archivos de salida */
    cout << "[*] Guardando reportes en la carpeta output/..." << endl;
    std::error_code errorDirectorio;
    std::filesystem::create_directories("output", errorDirectorio);
    if (errorDirectorio) {
        cerr << "[ERROR] No se pudo crear output/: " << errorDirectorio.message() << endl;
        return 3;
    }
    bool reportesGuardados = true;
    reportesGuardados &= guardarReporte("output/tokens.txt", strTokens);
    reportesGuardados &= guardarReporte("output/tabla_simbolos.txt", strTabla);
    reportesGuardados &= guardarReporte("output/tabla_semantica.txt", semantica.reporteSimbolos());
    reportesGuardados &= guardarReporte("output/ast.txt", strAST);
    reportesGuardados &= guardarReporte("output/ast.svg", strSVG);
    reportesGuardados &= guardarReporte("output/errores.txt", strDiagCompleto);
    reportesGuardados &= guardarReporte("output/ejecucion.txt", strEjecucion);

    if (!reportesGuardados) return 3;
    bool exitoTotal = programaAceptado && ejecucionCorrecta;
    cout << "\n" << (exitoTotal ? "Proceso finalizado con exito." : "Proceso finalizado con errores.") << endl;
    return exitoTotal ? 0 : 2;
}
