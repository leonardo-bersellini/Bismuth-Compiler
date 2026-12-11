#ifndef STRUCT_PROTOTYPES_H
#define STRUCT_PROTOTYPES_H

#include <string>
#include <vector>
#include <variant>

#include "core/symbols.h"

/**
 * STRUCTS
 * 
 * Questo header di utility contiene tutta la logica di gestione dei prototipi, e la tabella
 * stessa che ne salverà le dichiarazioni in fase di compilazione.
 * In questo modo, la struttura di memorizzazione dei prototipi dichiarati nel codice può
 * essere condivisa tra più moduli, tramite un registro singletone.
 */


// rappresenta un membro di una struttura
struct StructMember
{
    std::string name;
    Symbol symbol;

    Type getType() const {
        // solo variabili in una struct
        return std::get<VariableSymbol>(symbol.category).type;
    }
};

// rappresenta un prototipo di una struct, 
// ovvero la definizione di una struttura.
struct StructPrototype
{
    std::string name; 
    std::vector<StructMember> members;
};

// registro globale delle strutture
struct StructPrototypeRegistry
{
public:
    void clear() { prototypes.clear(); }

    void add(StructPrototype p) 
    {
        std::string name = p.name;
        prototypes.insert({std::move(name), std::move(p)});
    }

    bool contains(const std::string& name) const
    {
        return prototypes.contains(name);
    }

    const StructPrototype* find(const std::string& name) const
    {
        auto it = prototypes.find(name);
        return it == prototypes.end() ? nullptr : &it->second;
    }

private:
    std::unordered_map<std::string, StructPrototype> prototypes;
};

// funzione di chiamata all'istanza statica
// pattern singletone

inline StructPrototypeRegistry& structTable()
{
    static StructPrototypeRegistry instance;
    return instance;
}


#endif //STRUCT_PROTOTYPES_H