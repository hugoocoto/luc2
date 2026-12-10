#ifndef SYMBOL_TABLES_H
#define SYMBOL_TABLES_H

#include "bt.h"
#include "helpers.h"
#include "type.h"

typedef struct Symbol {
        int whatever;
} Symbol;

typedef DA(BT) List_of_Trees;

typedef struct Sym_Table {
        List_of_Trees scopes;
} Sym_Table;

Sym_Table *symbol_table_new();
bool symbol_exists(Sym_Table *, const char *name);
int symbol_declare(Sym_Table *table, const char *name, const char *type);
void symbol_drop_scope(Sym_Table *table);
void symbol_add_scope(Sym_Table *table);
void symbol_table_print(Sym_Table *table);


// tmp until I add more info here
#define PRELOAD_TYPES(name, kwordname, ...)                   \
        if (symbol_declare(table, #name, #name)) {            \
                panic("Symbol " #name " already declared\n"); \
        }

#endif // !SYMBOL_TABLES_H
