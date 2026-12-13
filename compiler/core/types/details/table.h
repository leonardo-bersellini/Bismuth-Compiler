#ifndef TYPE_DETAILS_TABLE_H
#define TYPE_DETAILS_TABLE_H

#include <vector>
#include <functional>

//forward declaration
struct Type;

/**
 * TYPE-TABLE
 * La chiave è una funzione che ritorna un valore booleano.
 * true indica che la sua controparte (val) si occupa deìi quella coppia di tipi.
 * val prende quindi gli stessi parametri e ritorna il tipo.
 * Questo permette di avere sia come condizione che come valore una logica di controllo. 
 * 
 * Il tipo della tabella accetta una qualsiasi combinazione di argomenti, che vanno utilizzati
 * sia nell'invocazione alla chiave che al valore.
 * In questo modo, le varie tabelle possono differire nei parametri utilizzati per dedurre il
 * resulting type finale.
 */

template<typename... Args>
using table_key   = std::function<bool (Args...)>;
template<typename... Args>
using table_value = std::function<Type (Args...)>;

namespace types::__details::tables
{
    template<typename... Args>
    struct table_entry { table_key<Args...> key; table_value<Args...> val; };

    template<typename... Args>
    using type_table = std::vector<table_entry<Args...>>;
}

#endif // TYPE_DETAILS_TABLE_H