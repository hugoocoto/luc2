#include "compiler.h"
#include "lexer.h"
#include "symbol_tables.h"
#include <assert.h>
#include <setjmp.h>

// TODO: expressions not implemented
Expr *
parse_expression(__unused Lex_Loc loc)
{
        return NULL;
}

Node *compiler_stmt_get_block(Lex_Loc loc);
Node *compiler_stmt_get_exprstmt(Lex_Loc loc);
Node *compiler_stmt_get_assert(Lex_Loc loc);
Node *compiler_stmt_get_return(Lex_Loc loc);
Node *compiler_stmt_get_if(Lex_Loc loc);
Node *compiler_stmt_get_stmt(Lex_Loc loc);
Node *compiler_stmt_get_funcdecl(Lex_Loc loc);
Node *compiler_stmt_get_vardecl(Lex_Loc loc);
Node *compiler_stmt_get_declaration(Lex_Loc loc);
Node *compiler_stmt_get_pogram(Lex_Loc loc);

// the problem with jumps is that they are not re-entrant, at least as I think
// about them at the time of writing this.
jmp_buf error_buf;

void
report_error(Lex_Loc loc)
{
        printf("Parsing error: Could not identify what you want to do here:\n");
        lexer_report_loc(loc, 1);
        printf("Please fix your code before running the compiler again. Thanks.\n");
}

Sym_Table *
get_table_of_types()
{
        BACKTRACE();
        // maybe use a custom type
        static Sym_Table *table = NULL;
        if (table) return table;
        table = symbol_table_new();
        assert(table);
        return table;
}

Sym_Table *
get_table_of_functions()
{
        BACKTRACE();
        // maybe use a custom type
        static Sym_Table *table = NULL;
        if (table) return table;
        table = symbol_table_new();
        assert(table);
        return table;
}

Sym_Table *
get_table_of_names()
{
        BACKTRACE();
        // maybe use a custom type
        static Sym_Table *table = NULL;
        if (table) return table;
        table = symbol_table_new();
        assert(table);
        return table;
}

#define LON_DEFINE_NODE_NEW_BY_TYPE(upper, lower, ...)                       \
        static __unused Node *node_new_##lower(FUNCTION_PARAMS(__VA_ARGS__)) \
        {                                                                    \
                Node *node = calloc(1, sizeof(Node));                        \
                node->type = upper;                                          \
                return node;                                                 \
        }

LIST_OF_NODES(LON_DEFINE_NODE_NEW_BY_TYPE)

// pogram -> declaration* EOF
Node *
compiler_stmt_get_pogram(Lex_Loc __unused loc)
{
        BACKTRACE("loc (%d:%d)", loc.number_of.line, loc.number_of.offset);
        Node *n = node_new_program((Node_List) { 0 });
        Node *next;
        while ((next = compiler_stmt_get_declaration(loc))) {
                da_append(&n->as.program.stmts, next);
        }
        return n;
}

// declaration -> vardecl | funcdecl | stmt
Node *
compiler_stmt_get_declaration(Lex_Loc loc)
{
        BACKTRACE("loc (%d:%d)", loc.number_of.line, loc.number_of.offset);
        return compiler_stmt_get_vardecl(loc)  ?:
               compiler_stmt_get_funcdecl(loc) ?:
               compiler_stmt_get_stmt(loc)     ?:
                                                 (report_error(loc), NULL);
}

// vardecl -> IDENTIFIER IDENTIFIER ("=" expr)? ";"
//            ^^ type ^^ ^^ name ^^
Node *
compiler_stmt_get_vardecl(Lex_Loc __unused loc)
{
        BACKTRACE("loc (%d:%d)", loc.number_of.line, loc.number_of.offset);
        Lexeme lex;
        if (!lexer_consume_if_match_type(&loc, IDENTIFIER, &lex)) return NULL;
        const char *type = str_to_cstr(lex.location.ptr_to.lexeme, lex.length);

        if (!lexer_consume_if_match_type(&loc, IDENTIFIER, &lex)) return NULL;
        const char *name = str_to_cstr(lex.location.ptr_to.lexeme, lex.length);

        // do not check for name collision here. Let the symbol table do it.
        // because symbol_exists search in all the scopes. Maybe I can write the
        // alternative just for the last scope, but it's not done at the time of
        // writing this.

        if (!symbol_exists(get_table_of_types(), type)) {
                panic("Type does not exist error\n No yet implemented\n");
        }

        symbol_declare(get_table_of_names(), name, type);

        if (lexer_consume_if_match_type(&loc, EQUAL, NULL)) {
                panic("Assign value at declaration is not yet implemented\n");
        }

        Node *n = node_new_vardecl(name, type, NULL);
        return n;
}

// funcdecl -> IDENTIFIER IDENTIFIER "(" expr? ("," expr)* ")" block
Node *
compiler_stmt_get_funcdecl(Lex_Loc __unused loc)
{
        BACKTRACE("loc (%d:%d)", loc.number_of.line, loc.number_of.offset);
        return NULL;
        Node *n = node_new_funcdecl();
        return n;
}

// stmt -> block | assert | exprstmt | if | return
Node *
compiler_stmt_get_stmt(Lex_Loc __unused loc)
{
        BACKTRACE("loc (%d:%d)", loc.number_of.line, loc.number_of.offset);
        return compiler_stmt_get_block(loc)    ?:
               compiler_stmt_get_assert(loc)   ?:
               compiler_stmt_get_exprstmt(loc) ?:
               compiler_stmt_get_if(loc)       ?:
               compiler_stmt_get_return(loc)   ?:
                                                 (report_error(loc), NULL);
}

// if -> "if" "(" expr ")" declaration ("else" declaration)?
Node *
compiler_stmt_get_if(Lex_Loc __unused loc)
{
        BACKTRACE("loc (%d:%d)", loc.number_of.line, loc.number_of.offset);
        return NULL;
        Node *n = node_new_if();
        return n;
}

// return -> "return" expr ";"
Node *
compiler_stmt_get_return(Lex_Loc __unused loc)
{
        BACKTRACE("loc (%d:%d)", loc.number_of.line, loc.number_of.offset);
        return NULL;
        Node *n = node_new_return();
        return n;
}

// assert -> "assert" expr ";"
Node *
compiler_stmt_get_assert(Lex_Loc __unused loc)
{
        BACKTRACE("loc (%d:%d)", loc.number_of.line, loc.number_of.offset);
        return NULL;
        Node *n = node_new_assert();
        return n;
}

// exprstmt -> expr ";"
Node *
compiler_stmt_get_exprstmt(Lex_Loc __unused loc)
{
        BACKTRACE("loc (%d:%d)", loc.number_of.line, loc.number_of.offset);
        return NULL;
        Expr *expr = parse_expression(loc);
        if (!expr) {
                panic("Expected expression but something goes wrong. Error no yet implemented\n");
                return NULL;
        }
        lexer_expect_consume_and_get(&loc, SEMICOLON, error_buf, 0);
        Node *n = node_new_exprstmt();
        return n;
}

// block -> "{" (stmt ";")* "}"
Node *
compiler_stmt_get_block(Lex_Loc __unused loc)
{
        BACKTRACE("loc (%d:%d)", loc.number_of.line, loc.number_of.offset);
        return NULL;
        Node *n = node_new_block();
        return n;
}

void
parser_start(Lex_Loc loc)
{
        BACKTRACE("loc (%d:%d)", loc.number_of.line, loc.number_of.offset);
        // the problem with longjmp/setjmp is that it doesn't work for
        // re-entrant compilers. This is a problem for the future. Let's ignore
        // errors for now.

        if (setjmp(error_buf)) {
                panic("Jumped to error recovery but it's no yet implemented\n");
        }

        Node *root = compiler_stmt_get_pogram(loc);

        printf("root: %p\n", root);
}
