#ifndef TYPES_INCLUDE_H
#define TYPES_INCLUDE_H

/**
 * TYPES INCLUDE
 * 
 * Umbrella header per i vari file headers con le regole di gestione dei tipi.
 * 
 * I file inclusi hanno la stessa struttura, una tabella generale utilizzata da una
 * funzione apposita, che può essere utilizzata dai moduli esterni.
 * Il namespace types (utilizzato anche da esterni) contiene solo queste funzioni.
 * Il namespace __details (interno a types) indica utility utilizzate solo in questi moduli.
 * In namespace tables (interno a details) contiene le tabelle stesse.
 * 
 * Tutto ciò che è definito all'interno del namespace __details non può essere utilizzato da
 * elementi esterni al namespace stesso.
 * 
 * Le uniche funzioni pensate per essere utilizzate nei moduli esterni sono definite nel
 * namespace types, e richiamano elementi definiti in __details e nei suoi sottonamespace.
 * 
 * nota: le funzioni definite in details ed utilizzate nelle tabelle sono in snake_case, per 
 * indicare che non sono utilizzabili al di fuori di quel contesto interno.
 */

#include "details/promotion.h"
#include "details/operators.h"

#endif //TYPES_INCLUDE_H