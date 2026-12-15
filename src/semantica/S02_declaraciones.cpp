#include "../SemanticAnalyzer.h"

#include <limits>

void SemanticAnalyzer::registrarFuncion(const FunctionDeclNode& funcion, bool principal) {
    if (funciones.contains(funcion.nombre)) {
        informar("S2", funcion.linea, "Funcion '" + funcion.nombre + "' ya declarada en global");
        return;
    }
    Firma firma{&funcion, principal ? TipoSemantico{BaseLP::Int, {}} : leerTipo(funcion.tipoRetorno, funcion.linea), {}};
    for (const auto& param : funcion.parametros) firma.parametros.push_back(leerTipo(param.tipo, param.linea));
    registros.push_back({funcion.nombre, firma.retorno, "global", "funcion", nullopt, funcion.linea});
    funciones.emplace(funcion.nombre, std::move(firma));
}

void SemanticAnalyzer::declarar(const string& nombre, const TipoSemantico& tipo, const string& categoria, int linea) {
    auto& ambito = ambitos.back();
    if (!ambito.variables.emplace(nombre, tipo).second) {
        informar("S2", linea, "Identificador '" + nombre + "' ya declarado en " + ambito.nombre);
        return;
    }
    auto ancho = tipo.ancho();
    if (!ancho) return;
    if (offset > std::numeric_limits<uint64_t>::max() - *ancho) {
        informar("TIPO", linea, "Desplazamiento fuera de rango para '" + nombre + "'");
        return;
    }
    registros.push_back({nombre, tipo, ambito.nombre, categoria, offset, linea});
    offset += *ancho;
}
