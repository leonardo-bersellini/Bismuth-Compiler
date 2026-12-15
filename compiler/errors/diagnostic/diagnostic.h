#ifndef DIAGNOSTIC_H
#define DIAGNOSTIC_H

#include <iostream>
#include <optional>

#include "errors/errorlog.h"
#include "sourcemanager/sourcemanager.h"

#include "utils/ansi/ansi.h"
#include "utils/exceptions/bsmexcept.h"

/*
 * DIAGNOSTIC
 * 
 * Stampa in output una diagnostica dell'errore citando il codice sorgente.
 * Il semplice messaggio di errore viene renderizzato in modo visuale e più chiaro.
 * 
 * Formato del messaggio di errore:
 * 
 * filename:line:column: <severity>: "messaggio"
 *     line | source code;
 *          |            ^ <- indicatore dell'errore
 * 
 * ES:
 * test.bsm:1:21: error: undefined symbol: a
 *     1 |    int main() { return a; }
 *       |                        ^
 */

void print_diagnostic(const LogEntry& e, SourceManager* sm)
{
    // filename:line:column: 
    std::cout << ansi::color::yellow;
    std::cout << e.position.source_file << ":" 
              << e.position.line << ":" << e.position.column << ": ";
    std::cout << ansi::color::reset;

    // severity:
    if(e.type == LogType::Error) {
        std::cout << ansi::color::red;
        std::cout << "error: ";
    }
    if(e.type == LogType::Warning) {
        std::cout << ansi::color::magenta;
        std::cout << "warning: ";
    }
    std::cout << ansi::color::reset;

    // messaggio
    std::cout << e.message << std::endl;

    // render source code
    if(e.position.source_file.empty()) return;

    std::string spacer(4, ' ');

    std::optional<std::string> source_line = sm->getSourceCode(e.position.source_file, e.position.line);
    if(!source_line) throw bsm::exception("sourcemanager returned nullopt value");

    // line |   sorce-code
    std::cout << spacer << e.position.line << " |" << spacer;
    std::cout << *source_line << std::endl;

    //      |         ^  (indicatore di errore)
    std::size_t l = std::to_string(e.position.line).length(); //spazi occupati dal valore "line"
    std::cout << spacer << std::string(l, ' ') << " |" << spacer;

    if(e.position.column < 1) std::cout << "^" << std::endl;
    else  
        std::cout << std::string(e.position.column-1, ' ') << "^" << std::endl;

    return;
}

#endif // DIAGNOSTIC_H