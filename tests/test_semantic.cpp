#include "../src/Interpreter.h"
#include "../src/Lexer.h"
#include "../src/Parser.h"
#include "../src/SemanticAnalyzer.h"

#include <algorithm>
#include <array>
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace {
shared_ptr<ProgramNode> parsear(const string& fuente, GramaticaLP perfil = GramaticaLP::Documento) {
    Lexer lexer(fuente);
    lexer.analizar();
    assert(lexer.getErrores().empty());
    Parser parser(lexer.getTokens(), perfil);
    auto ast = parser.parsear();
    if (!parser.esAceptado()) cerr << parser.getReporteErrores();
    assert(parser.esAceptado());
    return ast;
}

string leer(const filesystem::path& ruta) {
    ifstream archivo(ruta);
    assert(archivo);
    ostringstream contenido;
    contenido << archivo.rdbuf();
    return contenido.str();
}

void probarReglas(const filesystem::path& ejemplos) {
    constexpr array casos{
        "S01_ambito_visible.lp", "S02_declaraciones.lp", "S03_asignacion.lp", "S04_aritmetica.lp",
        "S05_logica.lp", "S06_comparaciones.lp", "S07_condiciones.lp", "S08_indices.lp",
        "S09_llamadas.lp", "S10_retorno.lp"
    };
    SemanticAnalyzer semantica;
    for (size_t i = 0; i < casos.size(); ++i) {
        auto ast = parsear(leer(ejemplos / casos[i]));
        assert(!semantica.analizar(*ast));
        assert(semantica.errores().size() == 1);
        assert(semantica.errores().front().regla == "S" + to_string(i + 1));
        assert(semantica.errores().front().linea > 0);
        cout << casos[i] << " -> " << semantica.errores().front().regla << '\n';
    }
}

void probarTiposYOffsets(const filesystem::path& ejemplos) {
    auto ast = parsear(leer(ejemplos / "valido_tipos_y_offsets.lp"));
    SemanticAnalyzer semantica;
    assert(semantica.analizar(*ast));
    const auto& registros = semantica.simbolos();
    auto comprobar = [&registros](const string& nombre, const string& contexto,
                                  uint64_t ancho, uint64_t offset) {
        auto simbolo = find_if(registros.begin(), registros.end(), [&](const auto& s) {
            return s.nombre == nombre && s.contexto == contexto;
        });
        assert(simbolo != registros.end());
        assert(simbolo->tipo.ancho() == ancho && simbolo->offset == offset);
        return simbolo;
    };
    assert(comprobar("n", "calcular", 4, 0)->categoria == "parametro");
    comprobar("escala", "calcular", 8, 4);
    comprobar("letra", "calcular", 1, 12);
    comprobar("activo", "calcular", 1, 13);
    assert(comprobar("matriz", "calcular", 24, 14)->tipo.nombre() == "array(2, array(3, int))");
    comprobar("copia", "calcular", 24, 38);
    comprobar("n", "calcular/bloque1", 4, 62);
    comprobar("unidades", "main", 4, 0);
    comprobar("resultado", "main", 8, 12);
    Interpreter interprete(ast);
    assert(interprete.ejecutar());
    assert(interprete.getSalida() == "1.5 1.5 false\r\n");
}

void probarCasosAdicionales() {
    SemanticAnalyzer semantica;
    auto multiples = parsear("main() { int x; x = 1.5; y = 1; while (x) { } }");
    assert(!semantica.analizar(*multiples));
    assert(semantica.errores().size() == 3);
    auto duplicados = parsear("int f() { return 1; } int f() { return 2; } main() {} ");
    assert(!semantica.analizar(*duplicados));
    assert(semantica.errores().size() == 1 && semantica.errores().front().regla == "S2");
    auto dobleVariable = parsear("main() { int x,\n x; }");
    assert(!semantica.analizar(*dobleVariable));
    assert(semantica.errores().size() == 1 && semantica.errores().front().linea == 2);
    auto grande = parsear("main() { int[9223372036854775807] enorme; int[0] vacio; }");
    assert(!semantica.analizar(*grande));
    assert(semantica.errores().size() == 2);
    auto incompatible = parsear("void f() {} main() { int[2] a; int[3] b; int x; a = b; x = func f(); }");
    assert(!semantica.analizar(*incompatible));
    assert(semantica.errores().size() == 2);

    auto historico = parsear("void main() { float datos[2], x; datos[0] = 3; x = datos[0] / 2; println(x); return 0; }",
                             GramaticaLP::Extendida);
    assert(semantica.analizar(*historico));
    Interpreter interprete(historico);
    assert(interprete.ejecutar() && interprete.getSalida() == "1.5\r\n");
}
}

int main(int argc, char* argv[]) {
    const filesystem::path ejemplos = argc == 2 ? argv[1] : "tests/semantica";
    probarReglas(ejemplos);
    probarTiposYOffsets(ejemplos);
    probarCasosAdicionales();
}
