#include "../SemanticAnalyzer.h"

void SemanticAnalyzer::analizarCondicion(const ExprNode& condicion, const string& comando) {
    const auto tipo = tipoExpresion(condicion);
    if (tipo.valido() && !tipo.escalar(BaseLP::Boolean)) {
        informar("S7", condicion.linea, "La condicion de '" + comando + "' debe ser boolean");
    }
}
