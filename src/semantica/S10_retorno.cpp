#include "../SemanticAnalyzer.h"

void SemanticAnalyzer::analizarRetorno(const ReturnNode& retorno) {
    const auto tipo = tipoExpresion(*retorno.expresion);
    if (!retornoActual.acepta(tipo)) {
        informar("S10", retorno.linea, "Retorno incompatible en '" + ambitos.front().nombre + "': se esperaba " +
                 retornoActual.nombre() + " y se obtuvo " + tipo.nombre());
    }
}

void SemanticAnalyzer::validarSalida(const FunctionDeclNode& funcion, bool principal, bool retorna) {
    if (!principal && retornoActual.valido() && !retornoActual.escalar(BaseLP::Void) && !retorna) {
        informar("S10", funcion.linea, "La funcion '" + funcion.nombre + "' puede terminar sin retornar un valor");
    }
}
