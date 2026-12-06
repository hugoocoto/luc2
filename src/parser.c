#include "parser.h"
#include "expr.h"
#include "helpers.h"
#include "lexer.h"
#include <assert.h>
#include <setjmp.h>

// the problem with jumps is that they are not re-entrant, at least as I think
// about them at the time of writing this.
jmp_buf error_buf;

char *
parser_node_type_repr(Node_Type t)
{
        BACKTRACE("node type %d", t);
        // I don't use a lookup table because clang formatting breaks when I
        // define the X macro for each element of the table (the [XXX] = "YYY",)
        switch (t) {
                LIST_OF_NODES(LON_NAME_TO_SWITCH_CASE_THEN_REPR)
        default:
                panic("Unknown node type %d\n", t);
        }
}

static Lex_Loc compiler_stmt_get_block(Lex_Loc loc, Node **result);
static Lex_Loc compiler_stmt_get_exprstmt(Lex_Loc loc, Node **result);
static Lex_Loc compiler_stmt_get_assert(Lex_Loc loc, Node **result);
static Lex_Loc compiler_stmt_get_return(Lex_Loc loc, Node **result);
static Lex_Loc compiler_stmt_get_if(Lex_Loc loc, Node **result);
static Lex_Loc compiler_stmt_get_stmt(Lex_Loc loc, Node **result);
static Lex_Loc compiler_stmt_get_funcdecl(Lex_Loc loc, Node **result);
static Lex_Loc compiler_stmt_get_vardecl(Lex_Loc loc, Node **result);
static Lex_Loc compiler_stmt_get_declaration(Lex_Loc loc, Node **result);
static Lex_Loc compiler_stmt_get_program(Lex_Loc loc, Node **result);

Sym_Table *
get_table_of_types()
{
        BACKTRACE();
        // maybe use a custom type
        static Sym_Table *table = NULL;
        if (table) return table;
        table = symbol_table_new();
        LIST_OF_TYPES(PRELOAD_TYPES);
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
                ASSIGNMENTS_FROM_PARAMS(upper, lower, __VA_ARGS__);          \
                return node;                                                 \
        }

LIST_OF_NODES(LON_DEFINE_NODE_NEW_BY_TYPE)

// program -> declaration* EOF
Lex_Loc
compiler_stmt_get_program(Lex_Loc loc, Node **result)
{
        BACKTRACE("loc (%d:%d) node %p", loc.number_of.line, loc.number_of.offset, result);
        Node *next;

        *result = node_new_program((Node_List) { 0 });
        while (!lexer_match_type(loc, END_OF_FILE, NULL)) {
                printf("Next location to start with again:\n");
                lexer_report_loc(loc, 1);

                next           = NULL;
                Lex_Loc preloc = loc;
                loc            = compiler_stmt_get_declaration(loc, &next);

                if (loc.ptr_to.lexeme == preloc.ptr_to.lexeme) {
                        assert(next == NULL);
                        error("Nothing was consumed: Unknown token\n");
                        Lexeme lex = lexer_get(loc);
                        lexer_report_loc(lex.location, lex.length);
                        longjmp(error_buf, 1);
                }

                if (next == NULL) {
                        // for example leading semicolons
                        continue;
                }

                da_append(&(*result)->as.program.stmts, MEMDUP(*next));
        }
        return loc;
}

// declaration -> vardecl | funcdecl | stmt
Lex_Loc
compiler_stmt_get_declaration(Lex_Loc loc, Node **result)
{
        BACKTRACE("loc (%d:%d) node %p", loc.number_of.line, loc.number_of.offset, result);
        if ((loc = compiler_stmt_get_vardecl(loc, result), !*result) &&
            (loc = compiler_stmt_get_funcdecl(loc, result), !*result) &&
            (loc = compiler_stmt_get_stmt(loc, result), !*result)) {
                ;
        }
        return loc;
}

// vardecl -> IDENTIFIER IDENTIFIER ("=" expr)? ";"
//            ^^ type ^^ ^^ name ^^
Lex_Loc
compiler_stmt_get_vardecl(Lex_Loc loc, Node **result)
{
        BACKTRACE("loc (%d:%d) node %p", loc.number_of.line, loc.number_of.offset, result);
        Lexeme lex_name;
        Lexeme lex_type;
        Lex_Loc loc0 = loc; // loc at start

        if (!lexer_consume_if_match_type(&loc, IDENTIFIER, &lex_type)) return loc0;
        const char *type = str_to_cstr(lex_type.location.ptr_to.lexeme, lex_type.length);

        if (!lexer_consume_if_match_type(&loc, IDENTIFIER, &lex_name)) return loc0;
        const char *name = str_to_cstr(lex_name.location.ptr_to.lexeme, lex_name.length);

        // do not check for name collision here. Let the symbol table do it.
        // because symbol_exists search in all the scopes. Maybe I can write the
        // alternative just for the last scope, but it's not done at the time of
        // writing this.

        if (!symbol_exists(get_table_of_types(), type)) {
                symbol_table_print(get_table_of_types());
                error("Type '%s' does not exist\n", type);
                lexer_report_loc(lex_type.location, lex_type.length);
                longjmp(error_buf, 1);
        }

        DBG(type, "%s");
        DBG(name, "%s");
        if (symbol_declare(get_table_of_names(), name, type)) {
                error("Symbol %s already declared\n", name);
                // this report this hello, but it might be great to report the
                // other one too
                lexer_report_loc(lex_name.location, lex_name.length);
                longjmp(error_buf, 1);
        }

        Expr *value = NULL;
        if (lexer_consume_if_match_type(&loc, EQUAL, NULL)) {
                loc = parser_get_expr(loc, &value);
                if (value == NULL) {
                        Lexeme lex = lexer_get(loc);
                        error("Expected expression, found %s\n", lexer_lexeme_type_repr(lex.type));
                        lexer_report_loc(lex.location, lex.length);
                        longjmp(error_buf, 1);
                }
        }

        Lexeme lex;
        if (!lexer_consume_if_match_type(&loc, SEMICOLON, &lex)) {
                // this is the next lexeme start, It's better the current end
                // but this is not implemented so let's keep it as is
                warning("Don't forget your semicolons! Before\n");
                lexer_report_loc(loc, 1);
        }

        *result = node_new_vardecl(name, type, NULL);
        return loc;
}

// funcdecl -> IDENTIFIER IDENTIFIER "(" expr? ("," expr)* ")" block
Lex_Loc
compiler_stmt_get_funcdecl(Lex_Loc loc, __unused Node **result)
{
        BACKTRACE("loc (%d:%d) node %p", loc.number_of.line, loc.number_of.offset, result);
        return loc;
        __unused Node *n = node_new_funcdecl();
}

// stmt -> block | assert | exprstmt | if | return | ';'
Lex_Loc
compiler_stmt_get_stmt(Lex_Loc loc, Node **result)
{
        BACKTRACE("loc (%d:%d) node %p", loc.number_of.line, loc.number_of.offset, result);
        if ((loc = compiler_stmt_get_block(loc, result), !*result) &&
            (loc = compiler_stmt_get_assert(loc, result), !*result) &&
            (loc = compiler_stmt_get_exprstmt(loc, result), !*result) &&
            (loc = compiler_stmt_get_if(loc, result), !*result) &&
            (loc = compiler_stmt_get_return(loc, result), !*result) &&
            lexer_consume_if_match_type(&loc, SEMICOLON, NULL)) {
                warning("EMPTY STMT\n");
                ;
        }
        return loc;
}

// if -> "if" "(" expr ")" declaration ("else" declaration)?
Lex_Loc
compiler_stmt_get_if(Lex_Loc loc, __unused Node **result)
{
        BACKTRACE("loc (%d:%d) node %p", loc.number_of.line, loc.number_of.offset, result);
        return loc;
        __unused Node *n = node_new_if();
}

// return -> "return" expr ";"
Lex_Loc
compiler_stmt_get_return(Lex_Loc loc, __unused Node **result)
{
        BACKTRACE("loc (%d:%d) node %p", loc.number_of.line, loc.number_of.offset, result);
        return loc;
        __unused Node *n = node_new_return();
}

// assert -> "assert" expr ";"
Lex_Loc
compiler_stmt_get_assert(Lex_Loc loc, __unused Node **result)
{
        BACKTRACE("loc (%d:%d) node %p", loc.number_of.line, loc.number_of.offset, result);
        return loc;
        __unused Node *n = node_new_assert();
}

// exprstmt -> expr ";"
Lex_Loc
compiler_stmt_get_exprstmt(Lex_Loc loc, Node **result)
{
        BACKTRACE("loc (%d:%d) node %p", loc.number_of.line, loc.number_of.offset, result);
        Expr *expr;
        Lex_Loc loc0 = loc;

        loc = parser_get_expr(loc, &expr);
        if (!expr) {
                return loc0;
        }

        *result = node_new_exprstmt(expr);

        Lexeme lex;
        if (!lexer_consume_if_match_type(&loc, SEMICOLON, &lex)) {
                // this is the next lexeme start, It's better the current end
                // but this is not implemented so let's keep it as is
                warning("Don't forget your semicolons! Before\n");
                lexer_report_loc(loc, 1);
        }

        return loc;
}

// block -> "{" stmt* "}"
Lex_Loc
compiler_stmt_get_block(Lex_Loc loc, __unused Node **result)
{
        BACKTRACE("loc (%d:%d) node %p", loc.number_of.line, loc.number_of.offset, result);
        return loc;
        __unused Node *n = node_new_block();
}

// Just some helpers for readability (believe or not)
#define $I "%*s"
#define $S ind_inc *indent, ""
#define NEST(...)            \
        do {                 \
                indent++;    \
                __VA_ARGS__; \
                indent--;    \
        } while (0)
#define SELF(...) parser_print_ast(__VA_ARGS__)

void
parser_print_ast(Node *self)
{
        static int indent  = 0;
        static int ind_inc = 2;
        if (self == NULL) return;

        switch (self->type) {
        case STMT_PROGRAM:
                printf($I "[PROGRAM]\n", $S);
                da_foreach(stmt, self->as.program.stmts)
                {
                        NEST(SELF(*stmt));
                }
                break;

        case STMT_EXPRSTMT:
                printf($I "[EXPR STMT]\n", $S);
                NEST(printf($I, $S);
                     expr_print(self->as.exprstmt.value));
                putchar('\n');
                break;

        case STMT_VARDECL:
                printf($I "[VAR DECL]\n", $S);
                NEST(printf($I "Type: %s\n", $S, self->as.vardecl.type));
                NEST(printf($I "Name: %s\n", $S, self->as.vardecl.name));
                if (self->as.vardecl.value) {
                        NEST(printf($I "Value: ", $S);
                             expr_print(self->as.vardecl.value));
                        putchar('\n');
                } else {
                        NEST(printf($I "Value: Undefined\n", $S));
                }
                break;

        case STMT_DECLARATION:
        case STMT_FUNCDECL:
        case STMT_STMT:
        case STMT_IF:
        case STMT_RETURN:
        case STMT_ASSERT:
        case STMT_BLOCK:
        case NODE_NOT_ASSIGNED:
        case NODE_INVALID:
        default:
                panic("Branch %s not implemented\n",
                      parser_node_type_repr(self->type));
        }
}

Node *
parser_start(Lex_Loc loc, Lex_Loc *end_loc)
{
        BACKTRACE("loc (%d:%d)", loc.number_of.line, loc.number_of.offset);
        // the problem with longjmp/setjmp is that it doesn't work for
        // re-entrant compilers. This is a problem for the future. Let's ignore
        // errors for now.

        if (setjmp(error_buf)) {
                panic("Jumped to error recovery but it's not implemented\n");
        }

        Node *root = NULL;

        loc = compiler_stmt_get_program(loc, &root);
        if (end_loc) *end_loc = loc;

        return root;
}
