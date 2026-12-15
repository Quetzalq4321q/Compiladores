#include "../SemanticAnalyzer.h"

TipoSemantico SemanticAnalyzer::tipoAritmetico(const string& op, int linea, const TipoSemantico& izq,
                                                const TipoSemantico* der) {
    if (!izq.valido() || (der && !der->valido())) return {};
    if (izq.numerico() && (!der || der->numerico())) {
        const bool flotante = izq.escalar(BaseLP::Float) || (der && der->escalar(BaseLP::Float));
        return {flotante ? BaseLP::Float : BaseLP::Int, {}};
    }
    informar("S4", linea, "El operador '" + op + "' requiere operandos numericos: " +
             izq.nombre() + (der ? " y " + der->nombre() : ""));
    return {};
}
