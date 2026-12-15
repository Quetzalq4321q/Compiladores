#include "../SemanticAnalyzer.h"

#include <algorithm>

TipoSemantico SemanticAnalyzer::tipoLlamada(const FuncCallNode& llamada, bool exigeValor) {
    vector<TipoSemantico> argumentos;
    for (const auto& argumento : llamada.argumentos) argumentos.push_back(tipoExpresion(*argumento));
    const auto funcion = funciones.find(llamada.nombreFuncion);
    if (funcion == funciones.end()) {
        informar("S9", llamada.linea, "Funcion '" + llamada.nombreFuncion + "' no declarada");
        return {};
    }
    const auto& firma = funcion->second;
    if (argumentos.size() != firma.parametros.size()) {
        informar("S9", llamada.linea, "La funcion '" + llamada.nombreFuncion + "' espera " +
                 to_string(firma.parametros.size()) + " argumento(s) y recibio " + to_string(argumentos.size()));
    }
    for (size_t i = 0; i < std::min(argumentos.size(), firma.parametros.size()); ++i) {
        if (!firma.parametros[i].acepta(argumentos[i])) {
            informar("S9", llamada.argumentos[i]->linea, "Argumento " + to_string(i + 1) + " de '" +
                     llamada.nombreFuncion + "': se esperaba " + firma.parametros[i].nombre() +
                     " y se obtuvo " + argumentos[i].nombre());
        }
    }
    if (exigeValor && firma.retorno.escalar(BaseLP::Void)) {
        informar("S9", llamada.linea, "La funcion void '" + llamada.nombreFuncion + "' no produce un valor");
        return {};
    }
    return firma.retorno;
}
