#ifndef CODEGEN_SCOPE_STACK_H
#define CODEGEN_SCOPE_STACK_H

#include <string>
#include <unordered_map>

#include <llvm/IR/Value.h>

#include "core/types.h"
#include "utils/stack/scope_stack.h"

#include "utils/exceptions/bsmexcept.h"

/*
 * Questo header contiene una classe che funge da implementazione diretta della base
 * scope_stack. Questo è necessario per implementare un metodo che differisce dalla classe base.
 * Non sarebbe quindi possibile riutilizzare lo scope_stack direttamente nel codegen (creando un membro
 * utilizzando i typename dinamici), ma bisogna creare una classe intermedia che, per semplicità e 
 * correttezza, implementa direttamente i typename necessari per il codegen.
 */

struct VarInfo
{
    VarInfo() = default;
    
    VarInfo(llvm::Value* v, Type t, bool ptr)
        : llvmValue(v), type(t), isPtr(ptr) {}

    VarInfo(llvm::GlobalVariable* g, Type t)
        : llvmValue(g), type(t), isPtr(false) {}

    llvm::Value* llvmValue;
    Type type;
    bool isPtr;
};

class AllocaScopeStack : public scope_stack<std::string, VarInfo>
{
public:

    /*
     * Override del metodo base dello scopestack. Nel codegenerator, questo metodo è
     * inutile, poichè le sue responsabilità sono già suddivise in lookupGlobal e lookupLocal.
     * Questo metodo non può essere rimosso poichè sarebbe comunque accessibile la versione della
     * classe base.  
     */
    std::optional<VarInfo> lookupSymbol(const std::string& name) const override 
    {
        throw bsm::exception("this method should not be used");
    }

    /*
     * Cerca un simbolo per nome solo negli scope locali, dal più interno al più esterno.
     * Permette di determinare se un nome è un simbolo dello scope che si sta generando. 
     * Ritorna nullopt se il simbolo non è presente. Non lancia eccezioni.
     */
    std::optional<VarInfo> lookupLocal(const std::string& name) const
    {
        for (auto it = this->m_stack.rbegin(); it != this->m_stack.rend(); ++it)
        {
            auto found = it->find(name);
            if (found != it->end()) {
                return found->second;
            }
        }
        return std::nullopt;
    }

    /*
     * Metodo che permette la dichiarazione di una variabile globale llvm, salvata
     * nella mappa interna dedicata alle globals
     */
    void declareGlobal(const std::string& name, llvm::GlobalVariable* g, const Type t) {
        globals.insert({name, VarInfo(g, t)});
    }

    /*
     * Lookup specifico per la mappa delle variabili globali.
     */
    std::optional<VarInfo> lookupGlobal(const std::string& name) const {
        auto it = globals.find(name);
        if(it != globals.end()) return it->second;
        return std::nullopt;
    }

private:
    std::unordered_map<std::string, VarInfo> globals;

};

#endif //CODEGEN_SCOPE_STACK_H