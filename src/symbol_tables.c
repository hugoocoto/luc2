#include "symbol_tables.h"
#include "helpers.h"

#define BT_IMPLEMENTATION
#include "bt.h"

static BT *
get_last_scope(Sym_Table *table)
{
        BACKTRACE("table: %p", table);
        assert(table->scopes.count > 0);
        return &table->scopes.items[table->scopes.count - 1];
}

Sym_Table *
symbol_table_new()
{
        BACKTRACE();
        Sym_Table *table = calloc(1, sizeof(Sym_Table));
        da_append(&table->scopes, (BT) { 0 }); // add empty global scope
        return table;
}

bool
symbol_exists(Sym_Table *table, const char *key)
{
        BACKTRACE("table: %p, key: %s", table, key);
        da_foreach_reverse(scope, table->scopes)
        {
                if (bt_get(scope, key)) return true;
        }
        return false;
}

void
symbol_declare(Sym_Table *table, const char *key, __unused const char *type)
{
        BACKTRACE("table: %p, key: %s, type: %s", table, key, type);
        if (bt_get(get_last_scope(table), key)) {
                panic("Symbol already declared error. No yet implemented\n");
        }

        Symbol *s = NULL;
        bt_add(get_last_scope(table), key, s); // do not store anything for now
}
