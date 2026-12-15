#pragma once

#include "AST.h"
#include <cstdint>
#include <optional>
#include <unordered_map>

enum class BaseLP { Invalido, Int, Float, Char, Boolean, Texto, Void };

struct TipoSemantico {
    BaseLP base = BaseLP::Invalido;
    vector<uint64_t> dimensiones;

    bool operator==(const TipoSemantico&) const = default;
    bool valido() const;
    bool escalar(BaseLP tipo) const;
    bool numerico() const;
    bool acepta(const TipoSemantico& origen) const;
    string nombre() const;
    optional<uint64_t> ancho() const;
};

struct SimboloSemantico {
    string nombre;
    TipoSemantico tipo;
    string contexto;
    string categoria;
    optional<uint64_t> offset;
    int linea;
};

struct ErrorSemantico {
    string regla;
    int linea;
    string mensaje;
};

class SemanticAnalyzer {
public:
    bool analizar(const ProgramNode& programa);
    const vector<SimboloSemantico>& simbolos() const { return registros; }
    const vector<ErrorSemantico>& errores() const { return diagnosticos; }
    string reporteSimbolos() const;
    string reporteDiagnostico() const;

private:
    struct Firma {
        const FunctionDeclNode* declaracion;
        TipoSemantico retorno;
        vector<TipoSemantico> parametros;
    };
    struct Ambito {
        string nombre;
        unordered_map<string, TipoSemantico> variables;
    };

    unordered_map<string, Firma> funciones;
    vector<Ambito> ambitos;
    vector<SimboloSemantico> registros;
    vector<ErrorSemantico> diagnosticos;
    uint64_t offset = 0;
    size_t numeroBloque = 0;
    TipoSemantico retornoActual;
    bool analizado = false;

    TipoSemantico leerTipo(const string& declaracion, int linea);
    void registrarFuncion(const FunctionDeclNode& funcion, bool principal);
    void analizarFuncion(const FunctionDeclNode& funcion, bool principal);
    void declarar(const string& nombre, const TipoSemantico& tipo, const string& categoria, int linea);
    bool analizarBloque(const shared_ptr<ASTNode>& nodo, bool esRaiz = false);
    bool analizarComando(const ASTNode& nodo);
    TipoSemantico buscarVariable(const string& nombre, int linea);
    void analizarAsignacion(const AssignNode& asignacion);
    TipoSemantico tipoAritmetico(const string& op, int linea, const TipoSemantico& izq,
                                const TipoSemantico* der = nullptr);
    TipoSemantico tipoLogico(const string& op, int linea, const TipoSemantico& izq,
                            const TipoSemantico* der = nullptr);
    TipoSemantico tipoComparacion(const BinaryOpNode& expresion, const TipoSemantico& izq, const TipoSemantico& der);
    void analizarCondicion(const ExprNode& condicion, const string& comando);
    TipoSemantico tipoDestino(const string& nombre, const vector<shared_ptr<ExprNode>>& indices, int linea);
    TipoSemantico tipoExpresion(const ExprNode& expresion);
    TipoSemantico tipoOperacion(const BinaryOpNode& expresion);
    TipoSemantico tipoLlamada(const FuncCallNode& llamada, bool exigeValor);
    void analizarRetorno(const ReturnNode& retorno);
    void validarSalida(const FunctionDeclNode& funcion, bool principal, bool retorna);
    void informar(const string& regla, int linea, const string& mensaje);
};
