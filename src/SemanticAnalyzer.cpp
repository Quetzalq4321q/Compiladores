#include "SemanticAnalyzer.h"

#include <algorithm>
#include <charconv>
#include <limits>
#include <string_view>

namespace {
constexpr uint64_t maxAncho = std::numeric_limits<uint64_t>::max();

BaseLP basePorNombre(std::string_view nombre) {
    if (nombre == "int") return BaseLP::Int;
    if (nombre == "float") return BaseLP::Float;
    if (nombre == "char") return BaseLP::Char;
    if (nombre == "boolean") return BaseLP::Boolean;
    if (nombre == "string" || nombre == "texto") return BaseLP::Texto;
    if (nombre == "void") return BaseLP::Void;
    return BaseLP::Invalido;
}

}

bool TipoSemantico::valido() const { return base != BaseLP::Invalido; }

bool TipoSemantico::escalar(BaseLP tipo) const { return base == tipo && dimensiones.empty(); }

bool TipoSemantico::numerico() const { return escalar(BaseLP::Int) || escalar(BaseLP::Float); }

bool TipoSemantico::acepta(const TipoSemantico& origen) const {
    if (!valido() || !origen.valido()) return true; // Evita diagnósticos en cascada.
    return (*this == origen && base != BaseLP::Void) || (escalar(BaseLP::Float) && origen.escalar(BaseLP::Int));
}

string TipoSemantico::nombre() const {
    string tipo;
    switch (base) {
        case BaseLP::Int: tipo = "int"; break;
        case BaseLP::Float: tipo = "float"; break;
        case BaseLP::Char: tipo = "char"; break;
        case BaseLP::Boolean: tipo = "boolean"; break;
        case BaseLP::Texto: tipo = "texto"; break;
        case BaseLP::Void: tipo = "void"; break;
        case BaseLP::Invalido: return "<invalido>";
    }
    for (auto it = dimensiones.rbegin(); it != dimensiones.rend(); ++it) {
        tipo = "array(" + to_string(*it) + ", " + tipo + ")";
    }
    return tipo;
}

optional<uint64_t> TipoSemantico::ancho() const {
    if (!valido()) return nullopt;
    uint64_t total = 0;
    switch (base) {
        case BaseLP::Char: case BaseLP::Boolean: total = 1; break;
        case BaseLP::Int: total = 4; break;
        case BaseLP::Float: case BaseLP::Texto: total = 8; break;
        default: break;
    }
    for (uint64_t dimension : dimensiones) {
        if (dimension == 0 || total > maxAncho / dimension) return nullopt;
        total *= dimension;
    }
    return total;
}

bool SemanticAnalyzer::analizar(const ProgramNode& programa) {
    analizado = true;
    funciones.clear();
    registros.clear();
    diagnosticos.clear();
    ambitos.clear();

    for (const auto& funcion : programa.funciones) registrarFuncion(*funcion, false);
    if (programa.funcionPrincipal) registrarFuncion(*programa.funcionPrincipal, true);

    for (const auto& funcion : programa.funciones) analizarFuncion(*funcion, false);
    if (programa.funcionPrincipal) analizarFuncion(*programa.funcionPrincipal, true);
    else informar("S10", programa.linea, "Falta la funcion principal main");

    std::stable_sort(diagnosticos.begin(), diagnosticos.end(), [](const auto& a, const auto& b) {
        return a.linea < b.linea;
    });
    return diagnosticos.empty();
}

TipoSemantico SemanticAnalyzer::leerTipo(const string& declaracion, int linea) {
    size_t inicio = declaracion.find('[');
    TipoSemantico tipo{basePorNombre(std::string_view(declaracion).substr(0, inicio)), {}};
    while (inicio != string::npos && inicio < declaracion.size() && declaracion[inicio] == '[') {
        size_t fin = declaracion.find(']', inicio + 1);
        if (fin == string::npos) break;
        uint64_t dimension = 0;
        const char* limite = declaracion.data() + fin;
        const auto lectura = std::from_chars(declaracion.data() + inicio + 1, limite, dimension);
        if (lectura.ec != std::errc{} || lectura.ptr != limite || dimension == 0) {
            informar("TIPO", linea, "Dimension de arreglo invalida en '" + declaracion + "'");
            return {};
        }
        tipo.dimensiones.push_back(dimension);
        inicio = fin + 1;
    }
    if ((inicio != string::npos && inicio != declaracion.size()) || !tipo.ancho()) {
        informar("TIPO", linea, "Tipo invalido o ancho fuera de rango: '" + declaracion + "'");
        return {};
    }
    return tipo;
}

void SemanticAnalyzer::analizarFuncion(const FunctionDeclNode& funcion, bool principal) {
    const auto& firma = funciones.at(funcion.nombre);
    // Una redeclaración se diagnostica al registrar las firmas. La primera conserva su contrato.
    if (firma.declaracion != &funcion) return;

    ambitos.push_back({funcion.nombre, {}});
    offset = 0;
    numeroBloque = 0;
    retornoActual = firma.retorno;
    for (size_t i = 0; i < funcion.parametros.size(); ++i) {
        const auto& param = funcion.parametros[i];
        declarar(param.nombre, firma.parametros[i], "parametro", param.linea);
    }
    const bool retorna = analizarBloque(funcion.bloque, true);
    validarSalida(funcion, principal, retorna);
    ambitos.pop_back();
}

bool SemanticAnalyzer::analizarBloque(const shared_ptr<ASTNode>& nodo, bool esRaiz) {
    if (!nodo) return false;
    const auto* bloque = dynamic_cast<const BlockNode*>(nodo.get());
    if (!bloque) return analizarComando(*nodo);
    if (!esRaiz) {
        ambitos.push_back({ambitos.back().nombre + "/bloque" + to_string(++numeroBloque), {}});
    }
    for (const auto& declaracion : bloque->variables) {
        const auto tipoBase = leerTipo(declaracion->tipo, declaracion->linea);
        for (size_t i = 0; i < declaracion->nombres.size(); ++i) {
            const auto& declarador = declaracion->nombres[i];
            const int linea = i < declaracion->lineasNombres.size() ? declaracion->lineasNombres[i] : declaracion->linea;
            const auto indice = declarador.find('[');
            const auto tipo = indice == string::npos ? tipoBase : leerTipo(
                declaracion->tipo.substr(0, declaracion->tipo.find('[')) + declarador.substr(indice), linea);
            declarar(declarador.substr(0, indice), tipo, "variable", linea);
        }
    }
    bool retorna = false;
    for (const auto& comando : bloque->comandos) {
        if (comando && analizarComando(*comando)) retorna = true;
    }
    if (!esRaiz) ambitos.pop_back();
    return retorna;
}

bool SemanticAnalyzer::analizarComando(const ASTNode& nodo) {
    if (const auto* asignacion = dynamic_cast<const AssignNode*>(&nodo)) {
        analizarAsignacion(*asignacion);
    } else if (const auto* lectura = dynamic_cast<const ScanfNode*>(&nodo)) {
        for (const auto& termino : lectura->terminos) tipoDestino(termino.id, termino.dimensiones, termino.linea);
    } else if (const auto* escritura = dynamic_cast<const PrintlnNode*>(&nodo)) {
        for (const auto& termino : escritura->terminos) tipoExpresion(*termino);
    } else if (const auto* seleccion = dynamic_cast<const IfNode*>(&nodo)) {
        analizarCondicion(*seleccion->condicion, "if");
        const bool siRetorna = analizarBloque(seleccion->bloqueSi);
        const bool sinoRetorna = analizarBloque(seleccion->bloqueSino);
        return siRetorna && sinoRetorna;
    } else if (const auto* repeticion = dynamic_cast<const WhileNode*>(&nodo)) {
        analizarCondicion(*repeticion->condicion, "while");
        analizarBloque(repeticion->bloque);
    } else if (const auto* retorno = dynamic_cast<const ReturnNode*>(&nodo)) {
        analizarRetorno(*retorno);
        return true;
    } else if (const auto* llamada = dynamic_cast<const FuncCallNode*>(&nodo)) {
        tipoLlamada(*llamada, false);
    }
    return false;
}

TipoSemantico SemanticAnalyzer::tipoExpresion(const ExprNode& expresion) {
    if (const auto* literal = dynamic_cast<const LiteralNode*>(&expresion)) {
        return {basePorNombre(literal->tipoDato), {}};
    }
    if (const auto* id = dynamic_cast<const IdentifierNode*>(&expresion)) {
        return tipoDestino(id->nombre, id->indices, id->linea);
    }
    if (const auto* operacion = dynamic_cast<const BinaryOpNode*>(&expresion)) return tipoOperacion(*operacion);
    if (const auto* operacion = dynamic_cast<const UnaryOpNode*>(&expresion)) {
        const auto tipo = tipoExpresion(*operacion->operando);
        if (operacion->op == "!") return tipoLogico(operacion->op, operacion->linea, tipo);
        return tipoAritmetico(operacion->op, operacion->linea, tipo);
    }
    if (const auto* llamada = dynamic_cast<const FuncCallNode*>(&expresion)) return tipoLlamada(*llamada, true);
    return {};
}

TipoSemantico SemanticAnalyzer::tipoOperacion(const BinaryOpNode& expresion) {
    const auto izq = tipoExpresion(*expresion.izq);
    const auto der = tipoExpresion(*expresion.der);
    const auto& op = expresion.op;
    if (op == "&&" || op == "||") return tipoLogico(op, expresion.linea, izq, &der);
    if (op == "==" || op == "!=" || op == "<" || op == "<=" || op == ">" || op == ">=") {
        return tipoComparacion(expresion, izq, der);
    }
    return tipoAritmetico(op, expresion.linea, izq, &der);
}

void SemanticAnalyzer::informar(const string& regla, int linea, const string& mensaje) {
    diagnosticos.push_back({regla, linea, mensaje});
}

string SemanticAnalyzer::reporteSimbolos() const {
    ostringstream salida;
    salida << "=== TABLA DE SIMBOLOS SEMANTICA LP ===\r\n"
           << "Nombre\tCategoria\tTipo\tAncho\tOffset\tContexto\tLinea\r\n";
    if (!analizado) salida << "Analisis semantico omitido por errores de lexico o sintaxis.\r\n";
    for (const auto& simbolo : registros) {
        const auto ancho = simbolo.tipo.ancho();
        salida << simbolo.nombre << '\t' << simbolo.categoria << '\t' << simbolo.tipo.nombre() << '\t'
               << (simbolo.offset && ancho ? to_string(*ancho) : "-") << '\t'
               << (simbolo.offset ? to_string(*simbolo.offset) : "-") << '\t'
               << simbolo.contexto << '\t' << simbolo.linea << "\r\n";
    }
    return salida.str();
}

string SemanticAnalyzer::reporteDiagnostico() const {
    ostringstream salida;
    salida << "\r\n[FASE 3: ANALISIS SEMANTICO]\r\n";
    if (!analizado) {
        salida << "Analisis semantico omitido por errores de lexico o sintaxis.\r\n";
        return salida.str();
    }
    salida << (diagnosticos.empty() ? "PROGRAMA SEMANTICAMENTE VALIDO" : "PROGRAMA SEMANTICAMENTE INVALIDO") << "\r\n";
    for (const auto& error : diagnosticos) {
        salida << '[' << error.regla << "] Linea " << error.linea << ": " << error.mensaje << "\r\n";
    }
    return salida.str();
}
