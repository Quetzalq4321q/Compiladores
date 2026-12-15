#include "../SemanticAnalyzer.h"

TipoSemantico SemanticAnalyzer::buscarVariable(const string& nombre, int linea) {
    for (auto ambito = ambitos.rbegin(); ambito != ambitos.rend(); ++ambito) {
        auto variable = ambito->variables.find(nombre);
        if (variable != ambito->variables.end()) return variable->second;
    }
    informar("S1", linea, "La variable '" + nombre + "' no ha sido declarada en un ambito visible");
    return {};
}
