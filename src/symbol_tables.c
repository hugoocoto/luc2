#include "symbol_tables.h"
#include "helpers.h"

#define BT_IMPLEMENTATION
#include "bt.h"

void
symbol_add_scope(Sym_Table *table)
{
        da_append(&table->scopes, (BT) { 0 });
}

void
symbol_drop_scope(Sym_Table *table)
{
        da_append(&table->scopes, (BT) { 0 });
}

static BT *
get_last_scope(Sym_Table *table)
{
        assert(table->scopes.count > 0);
        return &table->scopes.items[table->scopes.count - 1];
}

Sym_Table *
symbol_table_new()
{
        Sym_Table *table = calloc(1, sizeof(Sym_Table));
        symbol_add_scope(table);
        return table;
}

bool
symbol_exists(Sym_Table *table, const char *key)
{
        da_foreach_reverse(scope, table->scopes)
        {
                if (bt_get(scope, key)) {
                        return true;
                }
        }
        printf("  %s not found\n", key);
        return false;
}

int
symbol_declare(Sym_Table *table, const char *key, __unused const char *type)
{
        if (bt_get(get_last_scope(table), key)) {
                return 1;
        }

        Symbol *s = MEMDUP((Symbol) { 0 });
        bt_add(get_last_scope(table), key, s); // do not store anything for now
        return 0;
}

void
symbol_table_print(Sym_Table *table)
{
        BT *entry;
        da_foreach_reverse(scope, table->scopes)
        {
                for_bt_each(entry, scope)
                {
                        __unused Symbol *s = (Symbol *) entry->value;
                        char *name         = (char *) entry->key;
                        printf("name: %s\n", name);
                }
        }
}
