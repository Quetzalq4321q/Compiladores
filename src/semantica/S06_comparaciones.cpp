#include "../SemanticAnalyzer.h"

TipoSemantico SemanticAnalyzer::tipoComparacion(const BinaryOpNode& expresion, const TipoSemantico& izq,
                                                 const TipoSemantico& der) {
    if (!izq.valido() || !der.valido()) return {};
    const bool igualdad = expresion.op == "==" || expresion.op == "!=";
    const bool numericos = izq.numerico() && der.numerico();
    const bool caracteres = izq.escalar(BaseLP::Char) && izq == der;
    const bool comparablesEnIgualdad = igualdad && izq == der &&
        (izq.escalar(BaseLP::Boolean) || izq.escalar(BaseLP::Texto));
    if (numericos || caracteres || comparablesEnIgualdad) return {BaseLP::Boolean, {}};
    informar("S6", expresion.linea, "Operandos incompatibles con '" + expresion.op + "': " +
             izq.nombre() + " y " + der.nombre());
    return {};
}
