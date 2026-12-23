#ifndef CODEGENERATOR_H
#define CODEGENERATOR_H

#include "llvm/IR/IRBuilder.h"
#include <llvm/IR/Module.h>
#include "llvm/IR/LLVMContext.h"

#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/Type.h>
#include <llvm/IR/Value.h>
#include <llvm/IR/Constants.h>

//build target
#include <llvm/IR/LegacyPassManager.h>
#include <llvm/Support/TargetSelect.h>
#include <llvm/Support/FileSystem.h>
#include <llvm/Support/raw_ostream.h>
#include <llvm/MC/TargetRegistry.h>
#include <llvm/Target/TargetMachine.h>
#include <llvm/TargetParser/Host.h>

#include "core/AbstractSintaxTree.h"

#include "stacks/codegen_scopestack.h"
#include "stacks/loop_stack.h"

#include "utils/namespace/namespace.h"
#include "utils/struct/struct_registry.h"

// struttura di ritorno della generazione delle espressioni
struct ExprGenResult {
    llvm::Value* llvm_value;
    Type type;
};

class CodeGenerator
{
public:
    CodeGenerator();
    ~CodeGenerator() = default;

    void generate(const Program& program);
    void assignNamespaceTable(NamespaceTable& namespaceTable);

    void emitIR();      //ir code
    void buildTargetObj(const std::string &target_path, bool debug = false); //creazione target obj
    bool link(const std::string &objFile, const std::string &outputExe, bool debug = false); //linking exe from obj

private:
    llvm::LLVMContext Context;                              // Contesto llvm incluso dalle funzioni
    llvm::IRBuilder<> Builder;                              // Genera l'IR llvm
    std::unique_ptr<llvm::Module> Module;                   // Contenitore del codice generato

    // stack di scopes per mantenere lo shadowing dei valori allocati
    AllocaScopeStack scopeStack;

    //tabella namespace condivisa
    NamespaceTable* namespaceTable;

    //stack per loopcontext
    LoopStack loopStack;

    llvm::Type* getLLVMType(const Type &type);
    Type getType(llvm::Type *type);
    llvm::Constant* getDefaultValue(const Type& type);
    llvm::Constant* getConstantFromLiteral(const Expr* literal);
    llvm::Value* castValue(llvm::Value* value, PrimitiveType from, PrimitiveType to);
    llvm::Value* coerceValue(const ExprGenResult& source, const Type& destination);

    VarInfo resolveVariable(const std::string& name);

    VarInfo generateLValueAddress(const Expr* target);

    llvm::Value* getArrayBase(const VarInfo& arr);
    void copyArrayElements(VarInfo source, VarInfo destination);
    void generateArrayAssignment(const LiteralArrayExpr* arrLit, VarInfo destination);

    llvm::AllocaInst* createEntryAlloca(llvm::Type* ty, const std::string &name = "");
    
    void generateStmt(const Stmt* stmt);

    void generateScopeStmt(const BlockStmt* st);
    void generateDeclarationStmt(const DeclarationStmt* st);
    void generateFunctionStmt(const FunctionStmt* st);
    void generateReturnStmt(const ReturnStmt* st);
    void generateIfStmt(const IfStmt* st);
    void generateForStmt(const ForStmt* st);
    void generateWhileStmt(const WhileStmt* st);
    void generateSwitchStmt(const SwitchStmt* st);
    void generateNamespaceStmt(const NamespaceStmt* st);
    void generateOutputStmt(const OutputStmt* st);
    void generateOutputValue(const Expr*);
    void generateInputStmt(const InputStmt* st);
    void generateInputValue(const Expr*);

    std::vector<llvm::ConstantInt*> collectCaseLabels(const CaseStmt* c, const CaseStmt*& leaf);
    llvm::ConstantInt* generateConstantLabel(const Expr* label);

    ExprGenResult generateExpr(const Expr* expr);

    ExprGenResult generateBinaryExpr(const BinaryExpr* s);
    ExprGenResult generateShortCircuit(const BinaryExpr *s);
    ExprGenResult generateBinaryOp(TokenType op, ExprGenResult left, ExprGenResult right);
    ExprGenResult generateUnaryExpr(const UnaryExpr* expr);

};

#endif // CODEGENERATOR_H
