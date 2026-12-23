#ifndef TYPE_DETAILS_OPERATORS_H
#define TYPE_DETAILS_OPERATORS_H

#include "core/types.h"

#include <unordered_map>
#include <functional>

using type_pair        = std::pair<Type, Type>;
using binary_op_result = std::function<Type(Type, Type)>;
using unary_op_result  = std::function<Type(Type)>;

namespace types::__details::binary
{
    Type assign_result_type(Type, Type);
    Type addition_result_type(Type, Type);
    Type arithmetic_result_type(Type, Type);
    Type logical_result_type(Type, Type);
    Type relational_result_type(Type, Type);
    Type module_result_type(Type, Type);
}

namespace types::__details::unary
{
    Type logical_result_type(Type t);
    Type sign_result_type(Type t);
    Type address_result_type(Type t);
    Type deref_result_type(Type t);
}

namespace types::__details::tables
{
    // OPERATORS TABLE  {op} -> resulting_type()

    inline const std::unordered_map<TokenType, binary_op_result> binary_operators_table =
    {
        // [ = ]
        { TokenType::Equal, binary::assign_result_type},
        // [ +, -, /, *]
        { TokenType::Plus,  binary::addition_result_type},
        { TokenType::Minus, binary::arithmetic_result_type},
        { TokenType::Slash, binary::arithmetic_result_type},
        { TokenType::Star,  binary::arithmetic_result_type},
        // [ &&, || ]
        { TokenType::LogicalAnd, binary::logical_result_type},
        { TokenType::LogicalOr,  binary::logical_result_type},
        // [ ==, !=, >, >=, <, <= ]
        { TokenType::EqualEqual,   binary::relational_result_type},
        { TokenType::NotEqual,     binary::relational_result_type},
        { TokenType::Greater,      binary::relational_result_type},
        { TokenType::GreaterEqual, binary::relational_result_type},
        { TokenType::Less,         binary::relational_result_type},
        { TokenType::LessEqual,    binary::relational_result_type},
        // [ % ] 
        { TokenType::Percent, binary::module_result_type},
    };

    inline const std::unordered_map<TokenType, unary_op_result> unary_operators_table =
    {
        // [ ! ]
        { TokenType::LogicalNot, unary::logical_result_type},
        // [ +, - ]
        { TokenType::Plus,  unary::sign_result_type},
        { TokenType::Minus, unary::sign_result_type},
        // [ & ]
        { TokenType::Ampersand, unary::address_result_type},
        // [ * ]
        { TokenType::Star, unary::deref_result_type}
    };
}

namespace types
{
    inline Type binaryResultType(const TokenType& op, const Type& t1, const Type& t2)
    {
        if(t1.isError() || t2.isError()) 
            return PrimitiveType::Error;

        if(!__details::tables::binary_operators_table.contains(op))
            return PrimitiveType::Error;

        return __details::tables::binary_operators_table.at(op)(t1, t2);
    }

    inline Type unaryResultType(const TokenType& op, const Type& t1)
    {
        if(t1.isError()) return PrimitiveType::Error;

        if(!__details::tables::unary_operators_table.contains(op))
            return PrimitiveType::Error;
        
        return __details::tables::unary_operators_table.at(op)(t1);
    }
}

#endif // TYPE_DETAILS_OPERATORS_H