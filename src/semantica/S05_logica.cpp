#include "../SemanticAnalyzer.h"

TipoSemantico SemanticAnalyzer::tipoLogico(const string& op, int linea, const TipoSemantico& izq,
                                            const TipoSemantico* der) {
    if (!izq.valido() || (der && !der->valido())) return {};
    if (izq.escalar(BaseLP::Boolean) && (!der || der->escalar(BaseLP::Boolean))) return {BaseLP::Boolean, {}};
    informar("S5", linea, "El operador '" + op + "' requiere operandos boolean: " +
             izq.nombre() + (der ? " y " + der->nombre() : ""));
    return {};
}
