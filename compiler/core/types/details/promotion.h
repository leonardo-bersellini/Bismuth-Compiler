#ifndef TYPE_DETAILS_CONVERSIONS_H
#define TYPE_DETAILS_CONVERSIONS_H

#include "core/types.h"

#include "table.h"

namespace types::__details::tables
{
    // PROMOTION TABLE  {type, type} -> promotion type
    // T, T -> T              // due tipi uguali ritornano il tipo stesso
    // Err/Void, Any -> Err   // una coppia con errore o void ritorna errore
    inline const type_table<const Type&, const Type&> promotion_table = 
    {
        // int, double -> double
        {
            [](const Type& t1, const Type& t2) -> bool { return t1.is(PrimitiveType::Int) && t2.is(PrimitiveType::Double);},
            [](const Type& t1, const Type& t2) -> Type { return PrimitiveType::Double; }
        },
        // double, int -> double
        {
            [](const Type& t1, const Type& t2) -> bool { return t1.is(PrimitiveType::Double) && t2.is(PrimitiveType::Int);},
            [](const Type& t1, const Type& t2) -> Type { return PrimitiveType::Double; }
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