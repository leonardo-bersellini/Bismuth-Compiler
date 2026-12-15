#ifndef BSM_EXCEPT_FORMAT_H
#define BSM_EXCEPT_FORMAT_H

#include <iostream>
#include <string>

#include "bsmexcept.h"

#include "utils/ansi/ansi.h"

inline void raise_exception(const bsm::exception& e, const std::string& scope = std::string())
{
    std::cout << ansi::color::red; 

    std::cout << "bismuth execution encoutered an internal exception!" << std::endl;

    std::cout << "=> ";
    if(!scope.empty())  std::cout << scope << ": ";
    std::cout << e.what() << std::endl;

    std::cout << ansi::color::reset;
    
    return;
}

inline void raise_exception(const std::exception& e) 
{
    std::cout << ansi::color::red; 
    std::cout << "A runtime error of type std::exception occurred!" << std::endl;
    std::cout << "=> " << e.what() << std::endl;
    std::cout << "exception type id: " << typeid(e).name() << std::endl;
    std::cout << ansi::color::reset;

    return;
}

#endif // BSM_EXCEPT_FORMAT_H
