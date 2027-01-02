#include "operators.h"

#include "promotion.h"

namespace types::__details
{
    inline bool isNumeric(Type t)
    {
        if(!t.isPrimitive()) return false;

        return (t.is(PrimitiveType::Int) || t.is(PrimitiveType::Double));
    }
}

// BINARY METHODS

namespace types::__details
{
    Type binary::assign_result_type(Type dest, Type src)
    {
        if(dest.isError() || src.isError())
            return PrimitiveType::Error;

        // errore se entrambi ptr, e la sorgente ha pointee const mentre la destinazione no
        if(src.isPointer() && dest.isPointer()) {
            if(src.getAs<PointerType>().isPointeeConst() && !dest.getAs<PointerType>().isPointeeConst())
                return PrimitiveType::Error;
        }

        // ptr* = const array[] -> errore
        if(src.isArray() && src.isConst && dest.isPointer()) {
            if(!dest.getAs<PointerType>().isPointeeConst())
                return PrimitiveType::Error;
        }

        if(types::promotionType(dest, src) == dest)
            return dest;

        return Type{PrimitiveType::Error};
    }

    Type binary::addition_result_type(Type left, Type right)
    {
        if(left.isError() || right.isError())
            return PrimitiveType::Error;

        return std::visit(TypeVisitor{
            [&](const PrimitiveType& p) -> Type
            {
                if(!right.isPrimitive()) return PrimitiveType::Error;

                if(isNumeric(left) && isNumeric(right)) {
                    return arithmetic_result_type(left, right);
                }
                // Caso testuale
                if(left == PrimitiveType::Char && right == PrimitiveType::Char) 
                    return PrimitiveType::Char;

                return PrimitiveType::Error;
            },
            [](const PointerType& p) -> Type {
                return PrimitiveType::Error;
            },
            [](const NullType& n) -> Type {
                return PrimitiveType::Error;
            },
            [&](const ArrayType& a) -> Type {
                return PrimitiveType::Error;
            },
            [&](const StructType& s) -> Type {
                return PrimitiveType::Error;
            }
        }, left.category);
    }

    Type binary::arithmetic_result_type(Type left, Type right)
    {
        if(!isNumeric(left) || !isNumeric(right)) 
            return PrimitiveType::Error;

        return std::visit(TypeVisitor{
            [&](const PrimitiveType& p) 
            {
                if(!right.isPrimitive()) 
                    return PrimitiveType::Error;

                return(left == PrimitiveType::Double || right == PrimitiveType::Double)
                ? PrimitiveType::Double
                : PrimitiveType::Int;
            },
            [](const PointerType& p) {
                return PrimitiveType::Error;
            },
            [](const NullType& n) {
                return PrimitiveType::Error;
            },
            [&](const ArrayType& a) {
                return PrimitiveType::Error;
            },
            [&](const StructType& s) {
                return PrimitiveType::Error;
            }
        }, left.category);
    }


    Type binary::logical_result_type(Type left, Type right)
    {
        return (left.asPrimitive() == PrimitiveType::Bool && right.asPrimitive() == PrimitiveType::Bool)
                ? PrimitiveType::Bool
            : PrimitiveType::Error;
    }

    Type binary::relational_result_type(Type left, Type right)
    {
        if(!left.isPrimitive() || !right.isPrimitive())
            return PrimitiveType::Error;

        if(promotionType(left, right).isError())
            return PrimitiveType::Error;

        return PrimitiveType::Bool;
    }

    Type binary::module_result_type(Type left, Type right)
    {
        return (left.asPrimitive() == PrimitiveType::Int && right.asPrimitive() == PrimitiveType::Int) 
                ? PrimitiveType::Int
            : PrimitiveType::Error;
    }

} // namespace details

namespace types::__details
{
    // UNARY METHODS

    Type unary::logical_result_type(Type t)
    {
        return (t.asPrimitive() == PrimitiveType::Bool) 
            ? PrimitiveType::Bool
            : PrimitiveType::Error;
    }

    Type unary::sign_result_type(Type t)
    {
        if(!isNumeric(t)) 
            return PrimitiveType::Error;

        return t;
    }

    Type unary::address_result_type(Type t)
    {
        if(t.isPrimitive())
            return PointerType(t.asPrimitive());

        if(t.isPointer()) {
            const PointerType& p = t.getAs<PointerType>();
            return PointerType(p.base(), p.levels() + 1);
        }

        if(t.isArray())
            return PointerType(t.getAs<ArrayType>().elementType);

        return PrimitiveType::Error;
    }

    Type unary::deref_result_type(Type t)
    {
        if(t.isPointer())
            return t.getAs<PointerType>().pointee();

        return PrimitiveType::Error;
    }

} // namespace details
