#include "../SemanticAnalyzer.h"

void SemanticAnalyzer::analizarAsignacion(const AssignNode& asignacion) {
    const auto destino = tipoDestino(asignacion.id, asignacion.indices, asignacion.linea);
    const auto origen = tipoExpresion(*asignacion.expresion);
    if (!destino.acepta(origen)) {
        informar("S3", asignacion.linea, "Asignacion incompatible a '" + asignacion.id + "': " +
                 destino.nombre() + " recibe " + origen.nombre());
    }
}
