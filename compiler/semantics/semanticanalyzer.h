#ifndef SEMANTICANALYZER_H
#define SEMANTICANALYZER_H

#include <unordered_map>
#include <string>

#include "core/symbols.h"
#include "core/AbstractSintaxTree.h"
#include "errors/errorlog.h"

#include "utils/stack/scope_stack.h"
#include "utils/namespace/namespace.h"
#include "utils/struct/struct_registry.h"

// struttura di ritorno dell'analisi delle espressioni, racchiude i dati di analisi
struct ExprAnalysisResult {
    ExprAnalysisResult() = default;
    ExprAnalysisResult(const Type& t, const bool c = false) : type(t), isConst(c) {}
    Type type;
    bool isConst;
};

class SemanticAnalyzer
{
public:
    SemanticAnalyzer();

    void analyzeProgram(const Program& program, ErrorLog& errorLog);
    void assignNamespaceTable(NamespaceTable& namespaceTable);

private:
    // Permette una lista di scope diversi, insieme di tabelle dei simboli
    scope_stack<std::string, Symbol> scopeStack; 
    
    // Funzione corrente (se esiste)
    const FunctionSymbol* currentFunction = nullptr; 
    //contatore dell'anidamento dei cicli iterativi
    int loopDepth = 0; 

    ErrorLog* errorLog;
    NamespaceTable* namespaceTable;

    void analyzeStmt(const Stmt* stmt);

    void analyzeBlockStmt(const BlockStmt* block);
    void analyzeDeclaration(const DeclarationStmt* s);
    void analyseFunction(const FunctionStmt* s);
    void analyzeReturn(const ReturnStmt* s);
    void analyzeIf(const IfStmt* s);
    void analyzeFor(const ForStmt* s);
    void analyzeWhile(const WhileStmt* s);
    void analyzeSwitch(const SwitchStmt* s);
    void analyzeNamespace(const NamespaceStmt* s);
    void analyzeOutput(const OutputStmt* s);
    void analyzeInput(const InputStmt* s);
    void analyzeStruct(const StructStmt* s);

    void analyzeCase(const CaseStmt* s, const PrimitiveType& switch_type);
    void analyzeDefault(const DefaultStmt* s);

    ExprAnalysisResult analyzeExpr(const Expr* expr);

    ExprAnalysisResult analyzeAssignmentExpr(const AssignmentExpr* s);
    ExprAnalysisResult analyzeOpComposedAssignmentExpr(const OpComposedAssignmentExpr* s);
    ExprAnalysisResult analyzeVariableExpr(const VariableExpr* s);
    ExprAnalysisResult analyzeArrayAccessExpr(const ArrayAccessExpr* s);
    ExprAnalysisResult analyzeObjectAccessExpr(const ObjectAccessExpr* s);
    ExprAnalysisResult analyzeLiteralArrayExpr(const LiteralArrayExpr* s);
    ExprAnalysisResult analyzeCallExpr(const CallExpr* s);
    ExprAnalysisResult analyzeUnaryExpr(const UnaryExpr* s);
    ExprAnalysisResult analyzeBinaryOperation(const BinaryExpr* expr);

    bool allPathsReturn(const Stmt* stmt) const;
    std::optional<Symbol> lookupSymbol(Qualifiers q, const std::string& name);
    bool discardsArrayConst(const Type& dest, const ExprAnalysisResult& src) const;
};

#endif // SEMANTICANALYZER_H
