#ifndef STRUCT_PROTOTYPES_H
#define STRUCT_PROTOTYPES_H

#include <string>
#include <vector>

#include "core/symbols.h"


// rappresenta un membro di una struttura
struct StructMember
{
    std::string name;
    Symbol symbol;
};

// rappresenta un prototipo di una struct, 
// ovvero la definizione di una struttura.
struct StructPrototype
{
    std::string name; 
    std::vector<StructMember> members;
};

// lista di prototipi, struttura helper 
struct StructPrototypeList
{
public:
    void add(const StructPrototype& p) 
    {
        if(contains(p.name)) return;
        prototypes.push_back(p);
    }

    bool contains(const std::string& name)
    {
        for(const StructPrototype& sp : prototypes) {
            if(sp.name == name) return true;
        }
        return false;
    }

private:
    std::vector<StructPrototype> prototypes;
};



#endif //STRUCT_PROTOTYPES_H