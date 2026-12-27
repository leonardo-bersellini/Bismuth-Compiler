#ifndef TYPE_DETAILS_CONVERSIONS_H
#define TYPE_DETAILS_CONVERSIONS_H

#include "core/types.h"

#include "table.h"

#include <variant>

// Dichiarazione di una promozione implicita tra tipi primitivi
// Il tipo risultante della promozione è il primo parametro
#define PRIMITIVE_PROMOTION(A, B) \
    [](const Type& t1, const Type& t2) -> bool { return t1.is(PrimitiveType::A) && t2.is(PrimitiveType::B);}, \
    [](const Type& t1, const Type& t2) -> Type { return PrimitiveType::A; } 

namespace types::__details::tables
{
    // PROMOTION TABLE  {type, type} -> promotion type
    // T, T -> T              // due tipi uguali ritornano il tipo stesso
    // Err/Void, Any -> Err   // una coppia con errore o void ritorna errore
    inline const type_table<const Type&, const Type&> promotion_table = 
    {
        // int, double -> int
        {
            PRIMITIVE_PROMOTION(Int, Double)
        },
        // double, int -> double
        {
            PRIMITIVE_PROMOTION(Double, Int)
        },
        // char, int -> char
        {
            PRIMITIVE_PROMOTION(Char, Int)
        },
        // int, char -> int
        {
            PRIMITIVE_PROMOTION(Int, Char)
        },
        //char[n], char[>n] -> char[>n] (un array è compatibile con un array più piccolo)
        {
            [](const Type& t1, const Type& t2) -> bool { return t1.isArray() && t2.isArray(); },
            [](const Type& t1, const Type& t2) -> Type { 
                if(std::get<ArrayType>(t1.category).size > std::get<ArrayType>(t2.category).size) return t1;
                else return t2;
            }
        },
        // ptr, nullptr -> ptr
        {
            [](const Type& t1, const Type& t2) -> bool { return t1.isPointer() && t2.isNullptr(); },
            [](const Type& t1, const Type& t2) -> Type { return t1; }
        },
        // T*, T[N] -> T* (decadimento a puntatore al primo elemento)
        {
            [](const Type& t1, const Type& t2) -> bool { if(!t1.isPointer() || !t2.isArray()) return false;
                        return t1.getAs<PointerType>().pointingType == t2.getAs<ArrayType>().elementType; },
            [](const Type& t1, const Type& t2) -> Type { return t1; }
        }
    };
}

namespace types
{
    inline Type promotionType(const Type& t1, const Type& t2)
    {
        if(t1.isError() || t2.isError()) 
            return Type{PrimitiveType::Error};

        if(t1.asPrimitive() == PrimitiveType::Void || t2.asPrimitive() == PrimitiveType::Void)
            return Type{PrimitiveType::Error};

        if(t1 == t2) return t1;

        for(const auto& entry : __details::tables::promotion_table)
        {
            if(entry.key(t1, t2)) return entry.val(t1, t2);
        }

        return Type{PrimitiveType::Error};
    }
}

#endif // TYPE_DETAILS_CONVERSIONS_H