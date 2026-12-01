#ifndef SYMBOL_TABLES_H
#define SYMBOL_TABLES_H

#include "bt.h"
#include "helpers.h"

typedef struct Symbol {
} Symbol;

typedef DA(BT) List_of_Trees;

typedef struct Sym_Table {
        List_of_Trees scopes;
} Sym_Table;

Sym_Table *symbol_table_new();
bool symbol_exists(Sym_Table *, const char *name);
void symbol_declare(Sym_Table *table, const char *name, const char *type);

#endif // !SYMBOL_TABLES_H
