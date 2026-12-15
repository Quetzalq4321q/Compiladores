#include "../SemanticAnalyzer.h"

TipoSemantico SemanticAnalyzer::tipoDestino(const string& nombre, const vector<shared_ptr<ExprNode>>& indices, int linea) {
    auto resultado = buscarVariable(nombre, linea);
    bool indicesValidos = true;
    for (const auto& indice : indices) {
        const auto tipo = tipoExpresion(*indice);
        if (!tipo.escalar(BaseLP::Int)) {
            if (tipo.valido()) informar("S8", indice->linea, "El indice de '" + nombre + "' debe ser int");
            indicesValidos = false;
        }
    }
    if (!resultado.valido()) return {};
    if (indices.size() > resultado.dimensiones.size()) {
        informar("S8", linea, "Cantidad de indices invalida para '" + nombre + "' de tipo " + resultado.nombre());
        return {};
    }
    if (!indicesValidos) return {};
    resultado.dimensiones.erase(resultado.dimensiones.begin(), resultado.dimensiones.begin() + indices.size());
    return resultado;
}
