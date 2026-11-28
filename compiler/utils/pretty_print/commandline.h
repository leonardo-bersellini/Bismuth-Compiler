#ifndef PRETTY_PRINT_CLI_H
#define PRETTY_PRINT_CLI_H

#include <iostream>

#include "driver/commandlineparser/commandlineparser.h"

inline void printBsmLogo()
{
    std::cout << " ____  _                     _   _        " << std::endl;
    std::cout << "| __ )(_)___ _ __ ___  _   _| |_| |__     " << std::endl;
    std::cout << "|  _ \\| / __| '_ ` _ \\| | | | __| '_ \\ " << std::endl;
    std::cout << "| |_) | \\__ \\ | | | | | |_| | |_| | | | " << std::endl;
    std::cout << "|____/|_|___/_| |_| |_|\\__,_|\\__|_| |_| " << std::endl;
    std::cout << std::endl;
}

inline void printOption(const CommandLineOption& opt, std::size_t indentation)
{
    // left spacer
    std::cout << "  ";

    // conteggio dei caratteri stampati per indentazione
    std::size_t printed_chars = 0;

    // stampa dei flag names
    for(std::size_t i =0; i < opt.names.size(); i++)
    {
        std::string prefix = (opt.names[i].size() > short_flag_size) ? "--" : "-";
        std::cout << prefix << opt.names[i];

        printed_chars += prefix.size() + opt.names[i].size();
            
        if(i + 1 < opt.names.size()) {
            std::cout << ", ";
            printed_chars += 2;
        }
    }
    if (!opt.valueName.empty()) {
        std::cout << " <" << opt.valueName << ">";
        printed_chars += 2 + opt.valueName.size() + 1;
    }

    // indentation e description
    std::string spacer = std::string(indentation-printed_chars, ' ');
    std::cout << spacer << opt.description << std::endl;
}  

#endif // PRETTY_PRINT_CLI_H