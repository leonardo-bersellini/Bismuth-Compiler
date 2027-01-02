#ifndef TYPES_H
#define TYPES_H

#include <string>
#include <optional>
#include <variant>

#include "tokens.h"

#include "utils/visitor/template_visitor.h"

template<class... Ts>
using TypeVisitor = overloaded<Ts...>;

/**
 *  TYPES
 *  Questo header contiene tutta la logica di gestione e creazione dei tipi delle variabili.
 *  La presenza di tutta la logica di promozione e conversione in questo documento permette
 *  l'esistenza di una sola "souce of thruth" nell logica dei tipi condivisa tra analizzatore
 *  semantico e code generator.
 */

enum class PrimitiveType {
    Int,   
    Double, 
    Char,
    Bool,
    Void,
    Error
};

struct Type; //forward

struct PointerType
{
    PointerType() : pointingType(PrimitiveType::Error), depth(1) 
    {}
    PointerType(PrimitiveType t, std::size_t d = 1, bool pointeeConst = false)
        : pointingType(t), depth(d == 0 ? 1 : d), pointeeConst(pointeeConst) 
    {}

    PrimitiveType base() const { return pointingType; }
    std::size_t levels() const { return depth; }
    bool isPointeeConst() const { return pointeeConst; }

    Type pointee() const; //forward

    bool operator==(const PointerType&) const = default;

private:
    PrimitiveType pointingType;
    std::size_t depth;
    bool pointeeConst = false;
};

// assegnabile a qualsiasi pointertype e a null'altro.
struct NullType {};

struct ArrayType 
{
    ArrayType() : elementType(PrimitiveType::Void), size(0) {}
    ArrayType(const PrimitiveType t, const std::size_t s) : elementType(t), size(s) {}
    PrimitiveType elementType;
    std::size_t size;

    bool operator==(const ArrayType& other) const {
        if(elementType != other.elementType) return false;
        return size == other.size;
    }

};

struct StructType
{
    StructType(const std::string& name) : _typename(name) {}
    // il tipo di struct è costituito solo dal suo nome (nome del prototipo)
    std::string _typename;

    bool operator==(const StructType& other) const {
        return this->_typename == other._typename;
    }
};

/*
 * Type
 * Type rappresenta il tipo di una variabile, che può essere primitivo o di un tipo più 
 * strutturato (come arraytype).
 * Per questo type non fa altro che contenere una variante che può assumere un valore possibile
 * del tipo di una variabile.
 */

// variante: possibili tipi assunti da Type
using TypeCategory = std::variant<PrimitiveType, PointerType, NullType, ArrayType, StructType>;

class Type {
public:
    TypeCategory category;
    bool isConst = false;

    Type() = default;
    ~Type() = default;

    template<typename T>
        requires std::constructible_from<TypeCategory, T>
    Type(T t, bool isConst = false) : category(t), isConst(isConst) {}

    Type(PrimitiveType p) : category(p) {}
    Type(NullType n)      : category(n) {}
    Type(PointerType p)   : category(p) {}
    Type(ArrayType a)     : category(a) {}
    Type(StructType s)    : category(s) {}

    bool is(PrimitiveType p) const {
        return std::holds_alternative<PrimitiveType>(category) && std::get<PrimitiveType>(category) == p;
    }
    bool isPrimitive() const {
        return std::holds_alternative<PrimitiveType>(category);
    }
    bool isPointer() const {
        return std::holds_alternative<PointerType>(category);
    }
    bool isNullptr() const {
        return std::holds_alternative<NullType>(category);
    }
    bool isArray() const {
        return std::holds_alternative<ArrayType>(category);
    }
    bool isStruct() const {
        return std::holds_alternative<StructType>(category);
    }

    bool isError() const {
        return std::visit(TypeVisitor{
            [](const PrimitiveType& p) { return p == PrimitiveType::Error; },
            [](const PointerType& p) { return p.pointee() == PrimitiveType::Error; },
            [](const NullType& n) { return false; },
            [](const ArrayType& a) { return a.elementType == PrimitiveType::Error; },
            [](const StructType& s) { return false; }
        }, category);
    }

    PrimitiveType asPrimitive() const {
        if (std::holds_alternative<PrimitiveType>(category)) return std::get<PrimitiveType>(category);
        return PrimitiveType::Error;
    }

    // da utilizzare insieme ai controlli booleani di tipo (può lanciare eccezioni)
    template<typename Ty>
        requires std::constructible_from<TypeCategory, Ty>
    Ty getAs() const {
        return std::get<Ty>(this->category);
    }

    bool operator==(const Type& other) const {
        return std::visit(TypeVisitor
        {
            [&](const PrimitiveType& p) { 
                if(!std::holds_alternative<PrimitiveType>(other.category)) 
                    return false;
                return p == std::get<PrimitiveType>(other.category); 
            },
            [&](const PointerType& p) {
                if(!std::holds_alternative<PointerType>(other.category)) 
                    return false;
                return p.pointee() == std::get<PointerType>(other.category).pointee();
            },
            [&](const NullType& n) {
                return other.isNullptr();
            },
            [&](const ArrayType& a) {
                if(!std::holds_alternative<ArrayType>(other.category)) 
                    return false;
                return a == std::get<ArrayType>(other.category); 
            },
            [&](const StructType& s) { 
                if(!std::holds_alternative<StructType>(other.category)) 
                    return false;
                return s == std::get<StructType>(other.category); 
            }
        }, category);
    }
};

inline Type PointerType::pointee() const
{
    if(depth > 1) return Type(PointerType(pointingType, depth - 1, pointeeConst));

    //il flag const diventa il const del tipo
    return Type(pointingType, pointeeConst);
}

#include "types/include.h"

namespace types
{
    //forward declaration
    Type binaryResultType(const TokenType&, const Type&, const Type&); 
    
    inline bool isAssignmentCompatible(const Type& destination, const Type& source);
    inline std::string toString(const Type& type);
    inline PrimitiveType toPrimitiveType(const std::string& typeName);
}

inline bool types::isAssignmentCompatible(const Type& destination, const Type& source)
{
    // evita di duplicare un errore già segnalato
    if(destination.isError() || source.isError()) return true;

    return !binaryResultType(TokenType::Equal, destination, source).isError();
}

inline std::string types::toString(const Type& type) 
{
    std::string _const = type.isConst ? "const " : "";

    return std::visit(TypeVisitor{
        [&](const PrimitiveType& t) -> std::string {
            switch(t) {
                case PrimitiveType::Int:    return _const + "int";
                case PrimitiveType::Double: return _const + "double";
                case PrimitiveType::Char:   return _const + "char";
                case PrimitiveType::Bool:   return _const + "bool";
                case PrimitiveType::Void:   return _const + "void";
                case PrimitiveType::Error:  return _const + "error";
            }
            return "Unknown";
        },
        [](const PointerType& p) -> std::string {
            std::string _const = p.isPointeeConst() ? "const " : "";
            return _const + types::toString(p.pointee()) + "*";
        },
        [](const NullType& n) -> std::string {
            return "nullptr";
        },
        [&](const ArrayType& a) -> std::string {
            std::string base_type = toString(Type{a.elementType});
            return _const + base_type + "[" + std::to_string(a.size) + "]";
        },
        [&](const StructType& s) -> std::string {
            return _const + s._typename;
        }

    }, type.category);
}

inline PrimitiveType types::toPrimitiveType(const std::string& typeName) 
{
    if (typeName == "int")    return PrimitiveType::Int;
    if (typeName == "double") return PrimitiveType::Double;
    if (typeName == "char")   return PrimitiveType::Char;
    if (typeName == "bool")   return PrimitiveType::Bool;
    if( typeName == "void")   return PrimitiveType::Void;
    return PrimitiveType::Error;
}

#endif // TYPES_H
