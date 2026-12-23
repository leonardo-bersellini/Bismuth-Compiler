#include "codegenerator.h"

#include <llvm/IR/Verifier.h>
#include <iostream>
#include <variant>

#include "linker/linker.h"

#include "utils/ansi/ansi.h"
namespace clr = ansi::color;

#include "utils/exceptions/bsmexcept.h"

/**
 * CODE GENERATION
 * Il codice viene generato utilizzando il framework llvm.
 * La classe CodeGenerator (this) funge da visitor dell'ast prodotto, che viene convertito
 * in codice llvm ir e llvm.
 *
 * Il codice passato al generatore non deve contenere error stmt, per una questione pratica e logica.
 * Per struttura stessa della codegen, infatti, il codice non può essere creato con errori; da questo
 * deriva il fatto che il generatore non prevede azioni per errorStmt o simili, eccetto controlli
 * di sicurezza.
 */

CodeGenerator::CodeGenerator()
    : Builder(Context)
{
    Module = std::make_unique<llvm::Module>("bsm-compiler_module", Context);
}

/*
 * Questa funzione si occupa di emettere, ovvero stampare in output, gli statement llvm ir
 * accumulati nel modulo, ovvero il programma convertito in llvm ir code.
 */

void CodeGenerator::emitIR()
{
    std::cout << "\nIR [llvm-generated]:" << std::endl;
    std::cout << "> module status: " << llvm::verifyModule(*Module, &llvm::errs()) << std::endl;
    
    std::cout << ansi::color::bright_black;
    Module->print(llvm::outs(), nullptr);
    std::cout << ansi::color::reset;
}

/*
 * Questa funzione si occupa di costruire un target e compilare il vero codice obj,
 * partendo dal codice IR di llvm.
 * Le funzioni utilizzate sono chiamatedi basso livello llvm che si occupano di inizializzare e
 * richiamare correttamente il sistea operativo per cui si genera il codice.
 * Questo codice llvm verrà compilato per un'architettura Windows.
 */

void CodeGenerator::buildTargetObj(const std::string& target_path, bool debug)
{
    //INIT TARGET
    llvm::InitializeNativeTarget();
    llvm::InitializeNativeTargetAsmPrinter();
    llvm::InitializeNativeTargetAsmParser();

    //CREA TARGETMACHINE
    auto TargetTriple = llvm::sys::getDefaultTargetTriple();

    if (llvm::verifyModule(*Module, &llvm::errs())) {
        llvm::errs() << (clr::red + "Modulo LLVM invalido\n" + clr::reset);
        return;
    }
    Module->setTargetTriple(TargetTriple);

    std::string Error;

    auto Target = llvm::TargetRegistry::lookupTarget(TargetTriple, Error);

    if (!Target) {
        llvm::errs() << (clr::red + Error + clr::reset);
        return;
    }

    llvm::TargetOptions opt;
    auto RM = std::optional<llvm::Reloc::Model>();

    auto TargetMachine = Target->createTargetMachine(TargetTriple, "x86-64", "", opt, RM);
    if (!TargetMachine) {
        llvm::errs() << (clr::red + "Impossibile creare TargetMachine\n" + clr::reset);
        return;
    }

    Module->setDataLayout(TargetMachine->createDataLayout());

    //CREAZIONE FILE OBJ
    std::error_code EC;

    llvm::raw_fd_ostream dest(target_path, EC, llvm::sys::fs::OF_None);
    if (EC) {
        std::cout << clr::red;
        std::cout << "Errore apertura file:" << EC.message() << std::endl;
        std::cout << clr::reset;
        return;
    }
    llvm::legacy::PassManager pass;

    if (TargetMachine->addPassesToEmitFile(pass, dest, nullptr, llvm::CodeGenFileType::ObjectFile))
    {
        llvm::errs() << (clr::red + "Cannot emit object file\n" + clr::reset);
        return;
    }

    pass.run(*Module.get());
    dest.flush();

    if(!debug) return;

    std::cout << "\nDebug info:";

    std::cout << clr::bright_black << std::endl;
    std::cout << "Target triple:" << TargetTriple << std::endl;
    std::cout << "Numero funzioni nel modulo:" << Module->size() << std::endl;
    std::cout << "dest.has_error():" << dest.has_error() << std::endl;

    std::cout << clr::reset << std::endl;

    return;
}

/*
 * Questa funzione si interfaccia con il vero codice di linking, in modo da isolare la
 * logica del linker e le inclusioni di windows.
 */

bool CodeGenerator::link(const std::string &objFile, const std::string &outputExe, bool debug)
{
    return linker::lld_link(objFile, outputExe, debug);
}

/// --- UTILITIES --- ///

/*
 * Funzione di utility, permette di convertire i tipi dell'ast in tipi llvm.
 */

llvm::Type* CodeGenerator::getLLVMType(const Type &type)
{
    return std::visit(TypeVisitor{
        [this](const PrimitiveType& t) -> llvm::Type* {
            switch(t) {
                case PrimitiveType::Int :    return llvm::Type::getInt32Ty(Context);
                case PrimitiveType::Double : return llvm::Type::getDoubleTy(Context);
                case PrimitiveType::Bool :   return llvm::Type::getInt1Ty(Context);
                case PrimitiveType::Char :   return llvm::Type::getInt8Ty(Context);
                case PrimitiveType::Void :   return llvm::Type::getVoidTy(Context);
                default : 
                    return nullptr;
            }
        },
        [this](const PointerType& p) -> llvm::Type* {
            return llvm::PointerType::getUnqual(Context);
        },
        [this](const NullType& n) -> llvm::Type* {
            return llvm::PointerType::getUnqual(Context);
        },
        [this](const ArrayType& a) -> llvm::Type* {
            return llvm::ArrayType::get(getLLVMType(Type(a.elementType)), a.size);
        },
        [this](const StructType& s) -> llvm::Type* {
            // se il tipo esiste già nel contesto viene restituito (evita duplicazione)
            llvm::StructType* sTy = llvm::StructType::getTypeByName(Context, s._typename);
            if(sTy) return sTy;

            const StructPrototype* proto = structTable().find(s._typename);
            if(!proto) throw bsm::exception("unknown struct type: " + s._typename);

            //creazione del tipo llvm::StructType senza corpo
            llvm::StructType* st = llvm::StructType::create(Context, s._typename);

            std::vector<llvm::Type*> members;
            for(const StructMember& m : proto->members)
                members.push_back(getLLVMType(m.getType()));

            st->setBody(members);
            return st;
        }
    }, type.category);
}

/*
 * Inversa di getLLVMType, permette di convertire i tipi di llvm in tipi
 * dell'enumerazione standard del nostro ast.
 */

Type CodeGenerator::getType(llvm::Type *type)
{
    if (type->isIntegerTy(1))
        return Type(PrimitiveType::Bool);

    if (type->isIntegerTy(8))
        return Type(PrimitiveType::Char);

    if (type->isIntegerTy(32))
        return Type(PrimitiveType::Int);

    if (type->isDoubleTy())
        return Type(PrimitiveType::Double);

    if (type->isVoidTy())
        return Type(PrimitiveType::Void);

    if(type->isArrayTy()) {
        PrimitiveType elementTy = getType(type->getArrayElementType()).asPrimitive();

        //dall'elemento singolo si deduce il tipo dell'array
        switch (elementTy) {
            case PrimitiveType::Int:
            case PrimitiveType::Double:
            case PrimitiveType::Char:
            case PrimitiveType::Bool:
                return Type{ArrayType(elementTy, type->getArrayNumElements())};

            default: return Type(PrimitiveType::Error);
        }
    }

    return Type(PrimitiveType::Error);
}

/*
 * Questa funzione restituisce un valore llvm di default per ogni tipo richiesto.
 * I valori di default sono utilizzati per inizializzare variabili globali non inizializzate 
 * nel codice ricevuto.
 */

llvm::Constant* CodeGenerator::getDefaultValue(const Type& type) 
{
    llvm::Type* llvmType = getLLVMType(type);
    return llvm::Constant::getNullValue(llvmType);
} 

/*
 * Questa funzione restituisce un valore llvm costante partendo da un espressione che
 * rappresenta un literal costante.
 */

llvm::Constant* CodeGenerator::getConstantFromLiteral(const Expr* literal)
{
    if(!literal->isConstantExpr()) {
        throw bsm::exception("literal expr is not constant");
    }

    auto generateConstLiteral = [this](const Expr* expr) 
    {
        if(auto d = dynamic_cast<const NumberExpr*>(expr)) {
            if(d->isInteger) {
                return llvm::ConstantInt::get(getLLVMType(Type(PrimitiveType::Int)), d->value);
            } else {
                return llvm::ConstantFP::get(getLLVMType(Type(PrimitiveType::Double)), d->value);
            }
        } 
        else if(auto c = dynamic_cast<const CharExpr*>(expr)) {
            return llvm::ConstantInt::get(getLLVMType(Type(PrimitiveType::Char)), c->value);
        }
        else if(auto b = dynamic_cast<const BooleanExpr*>(expr)) {
            return llvm::ConstantInt::get(getLLVMType(Type(PrimitiveType::Bool)), b->value);
        }
        else throw bsm::exception("internal error: global variable invalid initializer");
    };
    
    if(auto arr = dynamic_cast<const LiteralArrayExpr*>(literal)) 
    {
        llvm::Type* elemTy = getLLVMType(Type(arr->type.elementType));
        llvm::ArrayType* arrTy = llvm::ArrayType::get(elemTy, arr->elements.size());

        std::vector<llvm::Constant*> constants;
        constants.reserve(arr->elements.size());

        for(const auto& elemExpr : arr->elements)
        {
            if(!elemExpr->isConstantExpr()) {
                throw bsm::exception("codegen internal error: non-constant element in literal array");
            }
            
            constants.push_back(generateConstLiteral(elemExpr.get()));
        }

        return llvm::ConstantArray::get(arrTy, constants);
    } 
    else {
        return generateConstLiteral(literal);
    }
}

/*
 * Funzione che applica le conversioni implicite di tipo ai valori.
 * Questa funzione applica in automatico le conversioni fisiche di valore tramite api llvm,
 * ai values (llvm::Value*) di llvm.
 * 
 * Questa funzione non va utilizzata nel codice del codegenerator, è un utility richiamata
 * solamente dalla funzione coerceValue, e sarebbe incompleta se utilizzata da sola.
 *
 * Nota: E' di estrema importanza che rispecchi le regole di tipo condivise in types.h, in quanto
 * questa funzione non legge le regole, ma le applica soltanto.
 */

llvm::Value* CodeGenerator::castValue(llvm::Value *value, PrimitiveType from, PrimitiveType to)
{
    if(from == to) return value;

    if(from == PrimitiveType::Int && to == PrimitiveType::Double)
        return Builder.CreateSIToFP(value, getLLVMType(Type(PrimitiveType::Double)), "sitofp");

    //non ancora utilizzato in types.h, non valido
    if(from == PrimitiveType::Double && to == PrimitiveType::Int)
        return Builder.CreateFPToSI(value, getLLVMType(Type(PrimitiveType::Int)), "fptosi");

    // Cast non supportato
    return value;
}

/*
 * Il verbo "Coerce" indica una conversione implicita eseguita dal compilatore.
 * Questa funzione esegue le conversioni implicite sui valori llvm dove necessario.
 * E' un wrapper della logica dei tipi e dei cast sui valori llvm, e richiama castValue.
 * Va utilizzata ovunque ci sia un assegnazione di valore in una destinazione con tipo noto.
 */
llvm::Value* CodeGenerator::coerceValue(const ExprGenResult& source, const Type& destination)
{
    // array e struct non hanno conversioni implicite: il valore passa invariato
    if(!source.type.isPrimitive() || !destination.isPrimitive())
        return source.llvm_value;

    return castValue(source.llvm_value, source.type.asPrimitive(), destination.asPrimitive());
}

/*
 * Risolve il nome di una variabile, ritornando il puntatore llvm della variabile a 
 * cui quel nome si riferisce in quel punto del programma.
 * Permette di centralizzare la logica di risoluzione di una variabile.
 * In base alla posizione nel codice, la funzione esegue vari controlli per determinare a 
 * quale simbolo quel nome si riferisce, e come leggerne il valore.
 */
VarInfo CodeGenerator::resolveVariable(const std::string& name)
{
    // 1. Scope locali, lo shadowing locale vince
    if(auto local = scopeStack.lookupLocal(name)) {
        return *local;
    }

    // 2. Simboli definiti in un namespace (globali con nome mangled),
    // lette dal namespace più interno (vicino) a quello più esterno
    for(const std::string& candidate : namespaceTable->mangledCandidates(name))
    {
        if(auto g = scopeStack.lookupGlobal(candidate)) 
            return *g;
    }

    // 3. Variabili globali
    if(auto g = scopeStack.lookupGlobal(name))
        return *g;

    throw bsm::exception("codegen internal error: undeclared symbol '" + name + "'");
}

/*
 * Funzione di utility della codegeneration, permette di risalire all'indirizzo di alloca
 * di una variabile (considerata lvalue).
 * Risponde alla necessità di risalire all'indirizzo delle variabili su cui salvare un valore.
 */

VarInfo CodeGenerator::generateLValueAddress(const Expr* target)
{
    if(auto varExpr = dynamic_cast<const VariableExpr*>(target)) 
    {
        if(!varExpr->qualifiers.empty()) 
        {
            // variabile qualificata
            std::string mangled = namespaceTable->mangleQualifiedName(varExpr->qualifiers, varExpr->name);
            llvm::GlobalVariable* global = Module->getGlobalVariable(mangled);

            if(!global) {
                throw bsm::exception("codegen internal error: qualified global variable not found: " + mangled);
            }
            
            return scopeStack.lookupGlobal(mangled).value();
        }

        return resolveVariable(varExpr->name); // AllocaInst* locale o GlobalVariable
    }

    if(auto arrAccess = dynamic_cast<const ArrayAccessExpr*>(target)) 
    {
        // variabile dell'array base
        VarInfo arr = generateLValueAddress(arrAccess->base.get());
        // valore scalare di index
        llvm::Value* index = generateExpr(arrAccess->index.get()).llvm_value;
        llvm::Value* base = getArrayBase(arr);

        // gestione dei puntatori
        if(arr.type.isPointer())
        {
            const PointerType& pt = std::get<PointerType>(arr.type.category);
            Type elementType(pt.pointingType);

            llvm::Value* elementAddr = Builder.CreateGEP(
                getLLVMType(elementType), base, index, "ptr.elem.addr");

            return VarInfo(elementAddr, elementType);
        }
        
        //gestione array per valore
        llvm::Type* arrTy = getLLVMType(arr.type);

        std::vector<llvm::Value*> idx = {
            llvm::ConstantInt::get(llvm::Type::getInt32Ty(Context), 0),
            index
        };

        llvm::Value* elemAddr = Builder.CreateGEP(arrTy, base, idx, "arr.elem.addr");

        const ArrayType& at = std::get<ArrayType>(arr.type.category);

        return VarInfo(elemAddr, Type(at.elementType));
    }

    // ptr dereferentiation
    if(auto unary = dynamic_cast<const UnaryExpr*>(target); 
        unary && unary->op == TokenType::Star)
    {
        ExprGenResult ptr = generateExpr(unary->operand.get());

        if(!ptr.type.isPointer())
            throw bsm::exception("dereference of non-pointer");

        return VarInfo(ptr.llvm_value, ptr.type.getAs<PointerType>().pointingType);
    }

    throw bsm::exception("codegen internal error: unsupported lvalue expression");
}

/*
 * Data una variabile array (var info), ritorna l'indirizzo dei dati.
 * Permette di risalire ai dati di una variabile array, distinguendo tra un puntatore
 * (si esegue prima un load dei dati) oppure una variabile semplice.
 * 
 * Questo helper è da usare ogni volta in cui si accede agli elementi di un array,
 * partendo da un VarInfo, in modo da gestire l'eventualità di ptr.
 */
llvm::Value* CodeGenerator::getArrayBase(const VarInfo& arr)
{
    if(!arr.type.isPointer()) return arr.llvmValue;

    return Builder.CreateLoad(llvm::PointerType::getUnqual(Context), arr.llvmValue);
}

/*
 * Funzione di utility per array, permette di racchiudere la logica di copia degli elementi da 
 * un array ad un altro.
 * Copia tutti gli elementi di source, dentro a destination, mantenendone l'ordine.
 * Genera un operazione di llvm memcpy.
 */

void CodeGenerator::copyArrayElements(VarInfo source, VarInfo destination)
{
    if(!source.type.isArray() || !destination.type.isArray())
        throw bsm::exception("not both operands are arrays in array assignment");

    llvm::ArrayType* sourceTy = llvm::cast<llvm::ArrayType>(getLLVMType(source.type));
    llvm::ArrayType* destTy = llvm::cast<llvm::ArrayType>(getLLVMType(destination.type));

    if(sourceTy->getNumElements() > destTy->getNumElements()) 
        throw bsm::exception("source size is bigger than destination size in array assignment");

    const llvm::DataLayout& layout = Module->getDataLayout();
    llvm::Align align = layout.getABITypeAlign(sourceTy);

    Builder.CreateMemCpy(
        getArrayBase(destination), 
        align,
        getArrayBase(source), 
        align,
        layout.getTypeAllocSize(sourceTy).getFixedValue()
    );
}

/*
 * Funzione di utility, racchiude la logica di assegnazione di un array, riutilizza
 * internamente la copia degli elementi.
 */

void CodeGenerator::generateArrayAssignment(const LiteralArrayExpr* arrLit, VarInfo destination)
{
    auto srcVal = generateExpr(arrLit); // puntatore all'array temporaneo del literal

    copyArrayElements(VarInfo(srcVal.llvm_value, srcVal.type), destination);
}

/*
 * Funzione di utility, racchiude la logica di hoisting di un alloca.
 * Per Hoisting si intende la pratica di inserire la dichiarazione di una variabile temporanea
 * di una fuzione (per esempio un valore letterale che potrebbe essere allocato una sola volta),
 * nell'entry block dell'istruzione stessa, in modo da non dover eseguire la stessa allocazione per 
 * una variabile temporanea troppe volte.
 */

llvm::AllocaInst* CodeGenerator::createEntryAlloca(llvm::Type* type, const std::string &name) 
{
    // il builder risale all'entry block corrente
    llvm::Function* function = Builder.GetInsertBlock()->getParent();
    llvm::BasicBlock& entryBlock = function->getEntryBlock();

    // salvataggio del punto di inserimento corrente
    auto savedInsertPoint = Builder.saveIP();

    // l'alloca verrà salvato come prima istruzione dell'entry block
    Builder.SetInsertPoint(&entryBlock, entryBlock.begin());
    llvm::AllocaInst* alloc = Builder.CreateAlloca(type, nullptr, name);

    Builder.restoreIP(savedInsertPoint);
    return alloc;
}

/// --- ENTRY POINT, CODEGEN --- ///

/*
 * : Entry Point :
 * Funzione "entry point" della generazione del codice macchina.
 * Attiva la codegen a partire da un istanza di AST.
 * Come per le altre strutture, richiama ogni stmt in modo ricorsivo.
 */

void CodeGenerator::generate(const Program &program)
{
    scopeStack.push(); //scope globale

    for(const auto& st : program.statements)
    {
        generateStmt(st.get());
    }

    scopeStack.pop();
}

void CodeGenerator::assignNamespaceTable(NamespaceTable& namespaceTable)
{
    this->namespaceTable = &namespaceTable;
}

/*
 * Funzione di codegen per ogni stmt del programma.
 * Il codice di generazione di ogni stmt è racchiuso in funzioni helper per chiarezza e
 * pulizia del codice.
 */

void CodeGenerator::generateStmt(const Stmt *stmt)
{
    // Dichiarazione
    if(auto s = dynamic_cast<const DeclarationStmt*>(stmt))
    {
        generateDeclarationStmt(s); 
    }

    // Espressione
    else if(auto s = dynamic_cast<const ExpressionStmt*>(stmt))
    {
        generateExpr(s->expr.get()); 
    }

    // Scopes
    else if(auto s = dynamic_cast<const BlockStmt*>(stmt))
    {
        generateScopeStmt(s);
    }

    // Funzioni
    else if(auto s = dynamic_cast<const FunctionStmt*>(stmt))
    {
        generateFunctionStmt(s);
    }

    // If Stmt
    else if(auto s = dynamic_cast<const IfStmt*>(stmt))
    {
        generateIfStmt(s);
    }

    // While Stmt
    else if(auto s = dynamic_cast<const WhileStmt*>(stmt))
    {
        generateWhileStmt(s);
    }

    // For Stmt
    else if(auto s = dynamic_cast<const ForStmt*>(stmt))
    {
        generateForStmt(s);
    }

    // Return Stmt
    else if(auto s = dynamic_cast<const ReturnStmt*>(stmt))
    {
        generateReturnStmt(s);
    }

    // Switch Stmt
    else if(auto s = dynamic_cast<const SwitchStmt*>(stmt))
    {
        generateSwitchStmt(s);
    }

    // Namespace Stmt
    else if(auto s = dynamic_cast<const NamespaceStmt*>(stmt))
    {
        generateNamespaceStmt(s);
    }

    // Break Stmt
    else if(auto s = dynamic_cast<const BreakStmt*>(stmt))
    {
        //sposta l'insert point nel blocco break attuale

        llvm::Function* function = Builder.GetInsertBlock()->getParent();
        Builder.CreateBr(loopStack.back().breakTarget);

        llvm::BasicBlock* deadBB = llvm::BasicBlock::Create(Context, "after.break", function);
        Builder.SetInsertPoint(deadBB);
    }

    // Continue Stmt
    else if(auto s = dynamic_cast<const ContinueStmt*>(stmt))
    {
        //sposta l'insert point nel blocco continue attuale

        llvm::Function* function = Builder.GetInsertBlock()->getParent();

        Builder.CreateBr(loopStack.back().continueTarget);

        llvm::BasicBlock* deadBB = llvm::BasicBlock::Create(Context, "after.continue", function);
        Builder.SetInsertPoint(deadBB);
    }

    // Print Stmt
    else if(auto s = dynamic_cast<const OutputStmt*>(stmt))
    {
        generateOutputStmt(s);
    }

    // Read Stmt
    else if(auto s = dynamic_cast<const InputStmt*>(stmt))
    {
        generateInputStmt(s);
    }

    return;
}

/**
 * FUNZIONI DI GENERAZIONE STMT
 * Queste funzioni hanno il solo scopo di racchiudere la logica di generazione di ogni stmt,
 * in modo da esser richiamate dal dispath principale in caso di bisogno.
 * Questi codici utilizzano il builder llvm, che genera stmts in base alle variabili di ogni nodo ast.
 */

void CodeGenerator::generateScopeStmt(const BlockStmt *st)
{
    scopeStack.push();

    for(const auto& st : st->statements) {
        generateStmt(st.get());

        if (Builder.GetInsertBlock()->getTerminator()) {
            break;
        }
    }

    scopeStack.pop();
}

void CodeGenerator::generateDeclarationStmt(const DeclarationStmt *st)
{
    if(scopeStack.isGlobalScope()) 
    {
        llvm::Constant* constant;

        std::string st_name = namespaceTable->mangleName(st->name);

        if(st->initializer)
        {   
            constant = getConstantFromLiteral(st->initializer.get());
        } else {
            constant = getDefaultValue(st->type);
        }

        llvm::GlobalVariable* var = new llvm::GlobalVariable(
            *Module,
            getLLVMType(st->type), 
            st->isConst, 
            llvm::GlobalValue::ExternalLinkage,
            constant, 
            st_name
        );
        scopeStack.declareGlobal(st_name, var, st->type);

        return;
    }

    // alloca variabile locale (entry block)
    auto* alloc = createEntryAlloca(getLLVMType(st->type), st->name);
    scopeStack.declareSymbol(st->name, VarInfo(alloc, st->type));

    if(st->initializer) 
    {
        if(st->type.isArray()) {
            if(auto arrLiteral = dynamic_cast<const LiteralArrayExpr*>(st->initializer.get())) {
                generateArrayAssignment(arrLiteral, VarInfo(alloc, st->type));
            } else {
                //inizializzazione arr1 = arr2
                auto varExpr = dynamic_cast<const VariableExpr*>(st->initializer.get());
                VarInfo varInfo = generateLValueAddress(varExpr);
                
                copyArrayElements(varInfo, VarInfo(alloc, st->type));
            }
        } else {
            // store del valore in inizializzazione
            auto val = generateExpr(st->initializer.get());
            auto casted = coerceValue(val, st->type);
            Builder.CreateStore(casted, alloc);
        }
    }
}

void CodeGenerator::generateFunctionStmt(const FunctionStmt *st)
{
    std::string st_name = namespaceTable->mangleName(st->name);

    std::vector<llvm::Type*> args;
    for(const FunctionParam& p : st->params) 
    {
        if(p.type.isArray())
            args.push_back(llvm::PointerType::getUnqual(Context)); //come parametro decade ad indirizzo
        else
            args.push_back(getLLVMType(p.type));
    }

    auto *funcType = llvm::FunctionType::get(getLLVMType(st->returnType), args, false);

    auto *function = llvm::Function::Create(funcType, llvm::Function::ExternalLinkage,
                                            st_name, Module.get());

    auto *entry = llvm::BasicBlock::Create(Context, "entry", function);

    Builder.SetInsertPoint(entry);

    //creazione dello scope della funzione, con dichiarazione dei parametri come variabili
    scopeStack.push();

    int i = 0;
    for(auto& arg : function->args())
    {
        const FunctionParam& p = st->params[i];
        arg.setName(p.name);

        llvm::Type* allocType = getLLVMType(p.type);

        //allocazione dei parametri nell'entry block
        auto* alloc = createEntryAlloca(allocType, p.name);
        Builder.CreateStore(&arg, alloc);

        // simbolo (ptr se array)
        Type ty = p.type.isArray() ? PointerType(std::get<ArrayType>(p.type.category).elementType)
                                   : p.type; 
        scopeStack.declareSymbol(p.name, VarInfo(alloc, ty));

        i++;
    }

    generateStmt(st->body.get());

    //controllo dei terminatori
    //una funzione void può terminare senza return (aggiunta di un return void nell'ir)
    //una funzione non-void, per controllo semantico, ritorna in tutti i casi anche senza un 
    //return come terminatore e quindi si può aggiungere un unreachable come terminatore esplicito
    if(!Builder.GetInsertBlock()->getTerminator()) 
    {
        if(st->returnType.is(PrimitiveType::Void))
            Builder.CreateRetVoid();
        else 
            Builder.CreateUnreachable();
    }

    scopeStack.pop();
}

void CodeGenerator::generateReturnStmt(const ReturnStmt *st)
{
    if(st->value) {
        //return con value
        llvm::Value* value = generateExpr(st->value.get()).llvm_value;
        Builder.CreateRet(value);
        return;
    } 
        
    //return senza value
    Builder.CreateRetVoid();
}

void CodeGenerator::generateIfStmt(const IfStmt *st)
{
    llvm::Value* condition = generateExpr(st->condition.get()).llvm_value;

    llvm::Function *function = Builder.GetInsertBlock()->getParent();

    llvm::BasicBlock* thenBB = nullptr;
    llvm::BasicBlock* elseBB = nullptr;

    if(st->thenBranch) {
        // questo caso è garantito dal parser come sempre valido (!= nullptr)
        thenBB = llvm::BasicBlock::Create(Context, "then", function);
    }

    // prima di creare l'else, creiamo il blocco dove inserirlo
    if(st->elseBranch) {
        elseBB = llvm::BasicBlock::Create(Context, "else", function);
    }

    //merge block, punto di unione delle branch logiche dell'if
    llvm::BasicBlock* mergeBB = llvm::BasicBlock::Create(Context, "ifcont", function);

    //creazione delle branch codition
    llvm::BasicBlock* falseBlock = elseBB ? elseBB : mergeBB;

    Builder.CreateCondBr(condition, thenBB, falseBlock);
    Builder.SetInsertPoint(thenBB);

    //THEN
    if(st->thenBranch) {
        generateStmt(st->thenBranch.get());

        if (!Builder.GetInsertBlock()->getTerminator()) {
            Builder.CreateBr(mergeBB);
        }
    }

    //ELSE
    if(elseBB) {
        Builder.SetInsertPoint(elseBB);

        generateStmt(st->elseBranch.get());

        if (!Builder.GetInsertBlock()->getTerminator()) {
            Builder.CreateBr(mergeBB);
        }
    }

    //CONTINUA DOPO L'IF
    Builder.SetInsertPoint(mergeBB);
}

void CodeGenerator::generateForStmt(const ForStmt *st)
{
    llvm::Function* function = Builder.GetInsertBlock()->getParent();

    scopeStack.push();
    //init
    if (st->init) generateStmt(st->init.get());

    //creazione dei blocchi necessari
    llvm::BasicBlock* condBB =llvm::BasicBlock::Create(Context, "for.cond", function);
    llvm::BasicBlock* bodyBB =llvm::BasicBlock::Create(Context, "for.body", function);
    llvm::BasicBlock* updateBB = llvm::BasicBlock::Create(Context, "for.update", function);
    llvm::BasicBlock* afterBB = llvm::BasicBlock::Create(Context, "for.end", function);

    //popola lo stack dei loopcontext
    loopStack.push_back(LoopContext(afterBB, updateBB));

    //entra nel controllo della condizione
    Builder.CreateBr(condBB);
    Builder.SetInsertPoint(condBB);

    //crea il ciclo come branch logica
    if(st->condition) {
        llvm::Value *condition = generateExpr(st->condition.get()).llvm_value;
        Builder.CreateCondBr(condition, bodyBB, afterBB);
    } else {
        //loop infinito (senza condizione)
        Builder.CreateBr(bodyBB);
    }

    //body
    Builder.SetInsertPoint(bodyBB);
    if(st->body) generateStmt(st->body.get());

    //vai all'update al termine del ciclo
    if (!Builder.GetInsertBlock()->getTerminator()) {
        Builder.CreateBr(updateBB);
    }

    Builder.SetInsertPoint(updateBB);
    if(st->update) generateExpr(st->update.get());

    // ritorna al controllo della condizione
    if (!Builder.GetInsertBlock()->getTerminator()) {
        Builder.CreateBr(condBB);
    }

    Builder.SetInsertPoint(afterBB);

    loopStack.pop_back();
    scopeStack.pop();
}

void CodeGenerator::generateWhileStmt(const WhileStmt *st)
{
    llvm::Function* function = Builder.GetInsertBlock()->getParent();

    llvm::BasicBlock* condBB = llvm::BasicBlock::Create(Context, "wcond", function);
    Builder.CreateBr(condBB);

    //sposta il builder dentro condition block e genera la condizione
    Builder.SetInsertPoint(condBB);
    llvm::Value* condition = generateExpr(st->condition.get()).llvm_value;

    //creazione basicblocks, body e after
    llvm::BasicBlock *bodyBB = llvm::BasicBlock::Create(Context, "wbody", function);
    llvm::BasicBlock *afterBB = llvm::BasicBlock::Create(Context, "wend", function);

    loopStack.push_back(LoopContext(afterBB, condBB));

    //creazione condition branch
    Builder.CreateCondBr(condition, bodyBB, afterBB);

    //generazione body
    Builder.SetInsertPoint(bodyBB);
    if(st->body) {
        generateStmt(st->body.get());
    }

    loopStack.pop_back();

    if (!Builder.GetInsertBlock()->getTerminator()) {
        Builder.CreateBr(condBB);
    }

    //spostamento fuori dal while
    Builder.SetInsertPoint(afterBB);
}

void CodeGenerator::generateSwitchStmt(const SwitchStmt* st)
{
    llvm::Value* scrutinee_val = generateExpr(st->scrutinee.get()).llvm_value;
    llvm::Function* currentFunc = Builder.GetInsertBlock()->getParent();

    llvm::BasicBlock* defaultBB = llvm::BasicBlock::Create(Context, "switch.default", currentFunc);
    llvm::BasicBlock* mergeBB = llvm::BasicBlock::Create(Context, "switch.end", currentFunc);

    //creazione dello switch
    llvm::SwitchInst* switchInst = Builder.CreateSwitch(scrutinee_val, defaultBB);

    //generazione dei case
    for(const auto& c : st->cases)
    {
        const CaseStmt* leaf = nullptr; 
        auto labels = collectCaseLabels(c.get(), leaf);

        llvm::BasicBlock* caseBB = llvm::BasicBlock::Create(Context, "switch.case", currentFunc);

        for(auto* labelVal : labels) {
            switchInst->addCase(labelVal, caseBB);
        }

        //leaf contiene il body effettivo, che può essere condiviso da più labels
        Builder.SetInsertPoint(caseBB);
        //generazione del body
        for(const auto& s : leaf->body) {
            generateStmt(s.get());
        }
        if(!Builder.GetInsertBlock()->getTerminator()) {
            Builder.CreateBr(mergeBB);
        }
    }

    //creazione del default
    Builder.SetInsertPoint(defaultBB);
    if (st->_default) {
        for (const auto& s : st->_default->body) {
            generateStmt(s.get());
        }
    }
    if (!Builder.GetInsertBlock()->getTerminator()) {
        Builder.CreateBr(mergeBB);
    }

    Builder.SetInsertPoint(mergeBB);

}

/*
 * Funzione di generazione di un namespace.
 */

void CodeGenerator::generateNamespaceStmt(const NamespaceStmt* st)
{
    namespaceTable->push(st->name);

    // ogni stmt interessato gestisce in automatico la propria presenza dentro un namespace
    for(const auto& s : st->body) {
        generateStmt(s.get());
    }

    namespaceTable->pop();
}

/*
 * Funzione di generazione degli stmt di print (call di funzione buit-in).
 * La funzione di print deve convertire in modo automatico ogni tipo di variabile in
 * un array di caratteri.
 * 
 * La funzione di print si adatta anche a tipi non string, richiamando altre funzione runtime
 * di print specifiche, dedotte in base al tipo.
 * 
 * La funzione principale esegue la vera funzione di generazione per ogni valore.
 */

void CodeGenerator::generateOutputStmt(const OutputStmt* st)
{
    for(const auto& val : st->contents) 
        generateOutputValue(val.get());

    return;
}

void CodeGenerator::generateOutputValue(const Expr* ex)
{
    ExprGenResult expr = generateExpr(ex);

    llvm::Type* voidTy = getLLVMType(Type(PrimitiveType::Void));
    llvm::Type* exprTy = getLLVMType(expr.type);

    auto printWithConversion = [&](const std::string funcName)
    {
        llvm::FunctionType* funcTy = llvm::FunctionType::get(voidTy, { exprTy }, false);
        llvm::FunctionCallee callee = Module->getOrInsertFunction(funcName, funcTy);

        Builder.CreateCall(callee, { expr.llvm_value });
    };

    auto printString = [&](llvm::Value* str, const size_t len) 
    {
        llvm::Type* charPtrTy = llvm::PointerType::getUnqual(llvm::Type::getInt8Ty(Context));
        llvm::Type* sizeTy = llvm::Type::getInt64Ty(Context); //la funzione runtime legge size_t (uint64)
        llvm::Value* lenValue = llvm::ConstantInt::get(sizeTy, len);

        //funzione: void bsm_print(char[], size)
        llvm::FunctionType* funcTy = llvm::FunctionType::get(voidTy, {charPtrTy, sizeTy}, false);
        llvm::FunctionCallee callee = Module->getOrInsertFunction("bsm_print", funcTy);

        Builder.CreateCall(callee, {str, lenValue});
    };

    //dispath che richiama o costruisce la corretta funzione runtime di print
    //ritorna un booleano di controllo che specifica se il tipo è stato gestito
    bool handled = std::visit(TypeVisitor
    {
        [&](const PrimitiveType& p) -> bool {
            switch(p) {
                case PrimitiveType::Int:    printWithConversion("bsm_print_int");    return true;
                case PrimitiveType::Double: printWithConversion("bsm_print_double"); return true;
                case PrimitiveType::Bool:   printWithConversion("bsm_print_bool");   return true;
                case PrimitiveType::Char:   printWithConversion("bsm_print_char");   return true;
            }
            return false;
        },
        [] (const PointerType& p) -> bool {
            return false;
        },
        [] (const NullType& p) -> bool {
            return false;
        },
        [&](const ArrayType& a) -> bool {
            switch(a.elementType) {
                case PrimitiveType::Char:   printString(expr.llvm_value, a.size);    return true;
            }
            return false;
        },
        [&](const StructType& s) -> bool {
            return false;
        }
    }, expr.type.category);

    if(!handled) {
        throw bsm::exception("codegen internal error: unsupported type for print. type: " + types::toString(expr.type));
    }

    return;
}

/*
 * Questa funzione si occupa della generazione della funzione built-in di get-input.
 * Come per la funzione di print, la funzione di input varia in base al tipo del target,
 * ovvero in base al tipo della variabile da salvare.
 * 
 * La funzione di generazione principale richiama quella di generazione per ogni valore.
 */

void CodeGenerator::generateInputStmt(const InputStmt* st)
{
    for(const auto& val : st->targets)
        generateInputValue(val.get());

    return;
}

void CodeGenerator::generateInputValue(const Expr* ex)
{
    VarInfo targetInfo = generateLValueAddress(ex);

    llvm::Value* targetAddr = targetInfo.llvmValue;
    Type targetType = targetInfo.type;

    llvm::Type* boolTy = getLLVMType(Type(PrimitiveType::Bool));
    llvm::Type* targetTy = getLLVMType(targetType);

    // crea una chimata alla funzione runtime corretta
    // il runtime varia in base al tipo del target
    auto getInputWithConversion = [&](const std::string funcName)
    {
        //firma delle funzioni runtime: bool <runtime_name>(targetTy&)
        llvm::FunctionType* funcTy = llvm::FunctionType::get(boolTy, 
                                            //passaggio per riferimento
                                            { llvm::PointerType::getUnqual(targetTy) }, 
                                            false);
        llvm::FunctionCallee callee = Module->getOrInsertFunction(funcName, funcTy);

        Builder.CreateCall(callee, { targetAddr });
    };

    auto getInputString = [&](llvm::Value* str, const size_t len)
    {
        llvm::Type* charPtrTy = llvm::PointerType::getUnqual(llvm::Type::getInt8Ty(Context));
        llvm::Type* sizeTy = llvm::Type::getInt64Ty(Context); //la funzione runtime legge size_t (uint64)
        llvm::Value* lenValue = llvm::ConstantInt::get(sizeTy, len);

        //funzione: bool bsm_get_input(char[], size)
        llvm::FunctionType* funcTy = llvm::FunctionType::get(boolTy, {charPtrTy, sizeTy}, false);
        llvm::FunctionCallee callee = Module->getOrInsertFunction("bsm_get_input", funcTy);

        Builder.CreateCall(callee, {str, lenValue});
    };

    bool handled = std::visit(TypeVisitor
    {
        [&](const PrimitiveType& p) -> bool {
            switch(p) {
                case PrimitiveType::Int:    getInputWithConversion("bsm_get_input_int32"); return true;
                case PrimitiveType::Bool:   getInputWithConversion("bsm_get_input_bool");  return true;
                case PrimitiveType::Char:   getInputWithConversion("bsm_get_input_char");  return true;
            }
            return false;
        },
        [](const PointerType& p) -> bool {
            return false;
        },
        [] (const NullType& p) -> bool {
            return false;
        },
        [&](const ArrayType& a) -> bool {
            switch(a.elementType) {
                case PrimitiveType::Char:   getInputString(getArrayBase(targetInfo), a.size); return true;
            }
            return false;
        },
        [&](const StructType& s) -> bool {
            return false;
        }
    }, targetType.category);

    if(!handled) {
        throw bsm::exception("codegen internal error: unsupported type for get-input. type: " + types::toString(targetType));
    }

    return;
}

/*
 * Questa funzione di utility si occupa di raccogliere le label costanti di una serie di 
 * case stmts, che condividono lo stesso body annidato.
 * Ritorna anche il case finale (quello che contiene il body comune agli altri) per valore.
 * Il ritorno principale è un vettore di costanti, necessarie per llvm.
 */

std::vector<llvm::ConstantInt*> CodeGenerator::collectCaseLabels(const CaseStmt* c, const CaseStmt*& leaf) 
{
    std::vector<llvm::ConstantInt*> labels;
    labels.push_back(generateConstantLabel(c->label.get()));

    // se il body contiene un solo CaseStmt annidato, scendi ricorsivamente
    if (c->body.size() == 1) {
        if (auto nested = dynamic_cast<const CaseStmt*>(c->body[0].get())) {
            auto nestedLabels = collectCaseLabels(nested, leaf);
            labels.insert(labels.end(), nestedLabels.begin(), nestedLabels.end());
            return labels;
        }
    }

    leaf = c; // questo è il case con il body vero
    return labels;
}

/*
 * Questa utility permette di ottenere un oggetto llvm ConstantInt a partire da una label
 * di un case. Per tanto è costruita sulla struttura di un case label.
 */

llvm::ConstantInt* CodeGenerator::generateConstantLabel(const Expr* label)
{
    if (auto n = dynamic_cast<const NumberExpr*>(label)) {
        return llvm::ConstantInt::get(Context, llvm::APInt(32, static_cast<uint64_t>(n->value), true));
    }
    if (auto c = dynamic_cast<const CharExpr*>(label)) {
        return llvm::ConstantInt::get(Context, llvm::APInt(8, static_cast<uint64_t>(c->value), false));
    }

    // non dovrebbe mai accadere, garantito dall'analisi semantica
    throw bsm::exception("codegen internal error: non-constant case label reached codegen");
}


/**
 * FUNZIONI DI GENERAZIONE EXPR
 * Questa funzione si occupa del dispatch generale della generazione di ogni nodo expr.
 * La generazione dei nodi più complessi è racchiusa in funzioni helper per chiarezza e pulizia
 * del codice.
 */

ExprGenResult CodeGenerator::generateExpr(const Expr *expr)
{
    // Number Expression
    if(auto s = dynamic_cast<const NumberExpr*>(expr))
    {
        if(s->isInteger)
            return ExprGenResult {
                llvm::ConstantInt::get(getLLVMType(Type(PrimitiveType::Int)), (int)s->value),
                PrimitiveType::Int
            };
        else
            return ExprGenResult {
                llvm::ConstantFP::get(getLLVMType(Type(PrimitiveType::Double)), s->value),
                PrimitiveType::Double
            };
    }

    // Char Expression
    else if(auto s = dynamic_cast<const CharExpr*>(expr))
    {
        return ExprGenResult {
            llvm::ConstantInt::get(getLLVMType(Type(PrimitiveType::Char)), s->value),
            PrimitiveType::Char
        };
    }

    // Boolean Expression
    else if(auto s = dynamic_cast<const BooleanExpr*>(expr))
    {
        return ExprGenResult {
            llvm::ConstantInt::get(llvm::Type::getInt1Ty(Context), s->value),
            PrimitiveType::Bool
        };
    }

    // Assign Expr
    else if(auto s = dynamic_cast<const AssignmentExpr*>(expr))
    {
        VarInfo symbol = generateLValueAddress(s->target.get());

        if(symbol.type.isArray())
        {
            if(auto arrLit = dynamic_cast<const LiteralArrayExpr*>(s->value.get())) {
                generateArrayAssignment(arrLit, symbol);
            } else {
                // assegnazione di un array ad un altro: arr1 = arr2;
                auto varExpr = dynamic_cast<const VariableExpr*>(s->value.get());

                copyArrayElements(generateLValueAddress(varExpr), symbol);
            }
            return ExprGenResult{getArrayBase(symbol), symbol.type};

        } else {
            auto value = generateExpr(s->value.get());
            // conversione dal tipo del valore al tipo della variabile
            auto casted = coerceValue(value, symbol.type);

            Builder.CreateStore(casted, symbol.llvmValue);

            return ExprGenResult{casted, symbol.type};
        }
    }

    // Operator-Composed Assignment Expr
    else if(auto s = dynamic_cast<const OpComposedAssignmentExpr*>(expr))
    {
        VarInfo symbol = generateLValueAddress(s->assignment->target.get());

        auto loadSymbol = Builder.CreateLoad(getLLVMType(symbol.type), symbol.llvmValue);
        auto rhsValue = generateExpr(s->assignment->value.get());

        ExprGenResult currentValue{loadSymbol, symbol.type};
        ExprGenResult opResult = generateBinaryOp(s->op, currentValue, rhsValue);

        auto casted = coerceValue(opResult, symbol.type);

        Builder.CreateStore(casted, symbol.llvmValue);

        return ExprGenResult{casted, symbol.type};
    }

    // Variable Expression
    else if(auto s = dynamic_cast<const VariableExpr*>(expr))
    {
        VarInfo var;

        if(!s->qualifiers.empty()) 
        {
            //variabile qualified, cerca direttamente nel module tramite nome qualified
            std::string mangled = namespaceTable->mangleQualifiedName(s->qualifiers, s->name);
            llvm::GlobalVariable* g = Module->getGlobalVariable(mangled);

            var = scopeStack.lookupGlobal(mangled).value();

        } else {
            //nome singolo, carca nello scope
            var = resolveVariable(s->name);
        }

        llvm::Type* llvmTy = getLLVMType(var.type);

        if(var.type.isArray())
            // evita load singolo su un array
            return ExprGenResult{getArrayBase(var), var.type};

        return ExprGenResult {
            Builder.CreateLoad(llvmTy, var.llvmValue, s->name), 
            var.type,
        };
    }

    // Array Access Expr
    else if(auto s = dynamic_cast<const ArrayAccessExpr*>(expr))
    {
        VarInfo element = generateLValueAddress(s);

        return ExprGenResult
            {Builder.CreateLoad(getLLVMType(element.type), element.llvmValue), element.type};
    }

    // Array Literal Expression
    else if(auto s = dynamic_cast<const LiteralArrayExpr*>(expr))
    {
        llvm::ArrayType* arrType = llvm::cast<llvm::ArrayType>(getLLVMType(Type{s->type}));
        llvm::AllocaInst* array = createEntryAlloca(arrType);

        int index = 0;
        for(const auto& e : s->elements) 
        {
            llvm::Value* elementValue = generateExpr(e.get()).llvm_value;
            
            //utilizzato per calcolare la posizione dell'elemento nell'array
            std::vector<llvm::Value*> indices = {
                llvm::ConstantInt::get(llvm::Type::getInt32Ty(Context), 0),
                llvm::ConstantInt::get(llvm::Type::getInt32Ty(Context), index)
            };

            llvm::Value* elementPtr = Builder.CreateGEP(arrType, array, indices, "arr.elem");
            Builder.CreateStore(elementValue, elementPtr);

            index++;
        }

        return ExprGenResult{array, Type{s->type}};
    }

    // Nullptr Expression
    else if(auto s = dynamic_cast<const NullptrLiteralExpr*>(expr))
    {
        llvm::Value* val = llvm::ConstantPointerNull::get(llvm::PointerType::getUnqual(Context));
        return ExprGenResult{val, Type(NullType{})};
    }

    // Function Call Expression
    else if(auto s = dynamic_cast<const CallExpr*>(expr))
    {
        std::string func_name;

        if(!s->qualifiers.empty()) {
            //nome qualified
            func_name = namespaceTable->mangleQualifiedName(s->qualifiers, s->name);
        } else {
            func_name = namespaceTable->mangleName(s->name);
        }
        
        llvm::Function *callee = Module->getFunction(func_name);
        if(!callee) throw bsm::exception("internal compiler error: function not found in module: " + func_name);

        std::vector<llvm::Value*> args;
        for(const std::unique_ptr<Expr> &arg : s->args) {
            args.push_back(generateExpr(arg.get()).llvm_value);
        }

        return ExprGenResult {
            Builder.CreateCall(callee, args),
            getType(callee->getReturnType())
        };
    }

    // Binary Expression
    else if(auto s = dynamic_cast<const BinaryExpr*>(expr))
    {
        return generateBinaryExpr(s);
    }

    // Unary Expression
    else if(auto s = dynamic_cast<const UnaryExpr*>(expr))
    {
        return generateUnaryExpr(s);
    }

    return ExprGenResult{};
}

/*
 * Genera un espressione binaria, genera l'operando di sinistra e poi quello di destra,
 * a meno che l'operazione non sia di tipo short-circuit.
 */
ExprGenResult CodeGenerator::generateBinaryExpr(const BinaryExpr *s)
{
    if(s->op == TokenType::LogicalAnd || s->op == TokenType::LogicalOr)
        return generateShortCircuit(s);

    auto left = generateExpr(s->left.get());
    auto right = generateExpr(s->right.get());

    return generateBinaryOp(s->op, left, right);
}

/*
 * Genera un espressione binaria short-circuit, dove l'operando right è valutato in
 * dipendenza dell'operando left. Per generare questa operazione si differenziano le esecuzioni
 * degli operandi su blocchi differenti. La struttura utilizzata è un phi llvm.
 */
ExprGenResult CodeGenerator::generateShortCircuit(const BinaryExpr *s)
{
    bool isAnd = (s->op == TokenType::LogicalAnd);

    auto left = generateExpr(s->left.get()); 
    llvm::Function *fn = Builder.GetInsertBlock()->getParent();

    llvm::BasicBlock *leftEnd = Builder.GetInsertBlock();
    auto *rhsBB   = llvm::BasicBlock::Create(Context, "shortcircuit.rhs", fn);
    auto *mergeBB = llvm::BasicBlock::Create(Context, "shortcircuit.end", fn);

    // && : se L true valuto R, altrimenti no
    // || : se L true evito il controllo di R
    if (isAnd) Builder.CreateCondBr(left.llvm_value, rhsBB, mergeBB);
    else       Builder.CreateCondBr(left.llvm_value, mergeBB, rhsBB);

    Builder.SetInsertPoint(rhsBB);
    auto right = generateExpr(s->right.get());
    llvm::BasicBlock *rightEnd = Builder.GetInsertBlock();  // non rhsBB
    Builder.CreateBr(mergeBB);

    Builder.SetInsertPoint(mergeBB);
    auto *phi = Builder.CreatePHI(Builder.getInt1Ty(), 2);
    phi->addIncoming(Builder.getInt1(!isAnd), leftEnd);   // && -> false, || -> true
    phi->addIncoming(right.llvm_value, rightEnd);

    return ExprGenResult{phi, Type(PrimitiveType::Bool)};
}

// helper che racchiude la logica di generazione di un operatore binario
ExprGenResult CodeGenerator::generateBinaryOp(TokenType op, ExprGenResult left, ExprGenResult right)
{
    Type resultType = types::binaryResultType(op, left.type, right.type);
    Type promoteType = types::promotionType(left.type, right.type);

    // conversione implicita
    llvm::Value *L = coerceValue(left, promoteType);
    llvm::Value *R = coerceValue(right, promoteType);

    auto createArithmeticOp = [&](auto intOp, auto floatOp) -> ExprGenResult {
        llvm::Value *value;

        if(promoteType == PrimitiveType::Double) {
            value = floatOp();
        } else {
            value = intOp();
        }

        return {value, resultType};
    };

    switch(op) {

    case TokenType::Plus :
        return createArithmeticOp(
            [&] { return Builder.CreateAdd(L, R, "addtmp"); },
            [&] { return Builder.CreateFAdd(L, R, "faddtmp"); });

    case TokenType::Minus :
        return createArithmeticOp(
            [&] { return Builder.CreateSub(L, R, "subtmp"); },
            [&] { return Builder.CreateFSub(L, R, "fsubtmp"); });

    case TokenType::Star:
        return createArithmeticOp(
            [&] { return Builder.CreateMul(L, R, "multmp"); },
            [&] { return Builder.CreateFMul(L, R, "fmultmp"); });

    case TokenType::Slash:
        return createArithmeticOp(
            [&] { return Builder.CreateSDiv(L, R, "sdivtmp"); },
            [&] { return Builder.CreateFDiv(L, R, "fdivtmp"); });

    case TokenType::Percent:
        return createArithmeticOp(
            [&] { return Builder.CreateSRem(L, R, "sremtmp"); },
            [&] { throw bsm::exception("codegen internal error: invalid srem (%) float-point op"); 
                  return nullptr; });

    case TokenType::EqualEqual:
        return createArithmeticOp(
            [&] { return Builder.CreateICmpEQ(L, R, "cmptmp"); },
            [&] { return Builder.CreateFCmpOEQ(L, R, "fcmptmp"); });

    case TokenType::NotEqual:
        return createArithmeticOp(
            [&] { return Builder.CreateICmpNE(L, R, "cmptmp"); },
            [&] { return Builder.CreateFCmpONE(L, R, "fcmptmp"); });

    case TokenType::Less:
        return createArithmeticOp(
            [&] { return Builder.CreateICmpSLT(L, R, "cmptmp"); },
            [&] { return Builder.CreateFCmpOLT(L, R, "fcmptmp"); });

    case TokenType::Greater:
        return createArithmeticOp(
            [&] { return Builder.CreateICmpSGT(L, R, "cmptmp"); },
            [&] { return Builder.CreateFCmpOGT(L, R, "fcmptmp"); });

    case TokenType::LessEqual:
        return createArithmeticOp(
            [&] { return Builder.CreateICmpSLE(L, R, "cmptmp"); },
            [&] { return Builder.CreateFCmpOLE(L, R, "fcmptmp"); });

    case TokenType::GreaterEqual:
        return createArithmeticOp(
            [&] { return Builder.CreateICmpSGE(L, R, "cmptmp"); },
            [&] { return Builder.CreateFCmpOGE(L, R, "fcmptmp"); });

    case TokenType::LogicalAnd :

        return ExprGenResult{
            Builder.CreateAnd(L, R, "andtmp"),
            resultType
        };

    case TokenType::LogicalOr :

        return ExprGenResult{
            Builder.CreateOr(L, R, "ortmp"),
            resultType
        };

    } //end switch

    return ExprGenResult{};
}

ExprGenResult CodeGenerator::generateUnaryExpr(const UnaryExpr *expr)
{
    // operator&
    if(expr->op == TokenType::Ampersand) 
    {
        VarInfo operand = generateLValueAddress(expr->operand.get());

        if(!(operand.type.isPrimitive() || operand.type.isArray())) 
            throw bsm::exception("could not handle operator& on a type which is not array or primitive");
            
        Type ptrTy = operand.type.isPrimitive() ? PointerType(operand.type.asPrimitive())
                                                : PointerType(operand.type.getAs<ArrayType>().elementType);
        return ExprGenResult{operand.llvmValue, ptrTy};
    }

    // operator*
    if(expr->op == TokenType::Star)
    {
        VarInfo target = generateLValueAddress(expr);

        return ExprGenResult{
            Builder.CreateLoad(getLLVMType(target.type), target.llvmValue, "deref"),
            target.type
        };
    }

    //recursive call
    auto operand = generateExpr(expr->operand.get());

    auto createUnaryOp = [&](auto intOp, auto floatOp) -> ExprGenResult {
        llvm::Value* value;
        PrimitiveType resultType;

        if(operand.type.is(PrimitiveType::Double))
        {
            value = floatOp();
            resultType = PrimitiveType::Double;
        } else {

            value = intOp();
            resultType = PrimitiveType::Int;
        }

        return ExprGenResult { value, resultType };
    };

    switch(expr->op)
    {
    case TokenType::Minus :
        return createUnaryOp(
            [&]() { return Builder.CreateNeg(operand.llvm_value, "negtmp"); },
            [&]() { return Builder.CreateFNeg(operand.llvm_value, "fnegtmp"); });

    case TokenType::LogicalNot :
        // in llvm il ! logico si crea confrontando il valore per 0
        // !A => A != 0
        return createUnaryOp(
            [&]() { return Builder.CreateICmpEQ(operand.llvm_value, llvm::ConstantInt::get(operand.llvm_value->getType(), 0), "nottmp"); },
            [&]() { return Builder.CreateFCmpOEQ(operand.llvm_value, llvm::ConstantFP::get(operand.llvm_value->getType(), 0.0), "fnottmp"); }
            );
    }

    return ExprGenResult{};
}
