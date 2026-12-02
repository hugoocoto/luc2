#include "compiler.h"
#include "helpers.h"
#include "lexer.h"
#include "symbol_tables.h"
#include <assert.h>
#include <setjmp.h>

// the problem with jumps is that they are not re-entrant, at least as I think
// about them at the time of writing this.
jmp_buf error_buf;

#define LOE_DEFINE_EXPR_NEW_BY_TYPE(upper, lower, ...)                       \
        static __unused Expr *expr_new_##lower(FUNCTION_PARAMS(__VA_ARGS__)) \
        {                                                                    \
                Expr *expr = calloc(1, sizeof(Expr));                        \
                expr->type = upper;                                          \
                return expr;                                                 \
        }

LIST_OF_EXPRESSIONS(LOE_DEFINE_EXPR_NEW_BY_TYPE)

char *
parser_expr_type_repr(Expr_Type t)
{
        BACKTRACE("expr type %d", t);
        // I don't use a lookup table because clang formatting breaks when I
        // define the X macro for each element of the table (the [XXX] = "YYY",)
        switch (t) {
                LIST_OF_EXPRESSIONS(LOE_NAME_TO_SWITCH_CASE_THEN_REPR)
        default:
                panic("Unknown expr type %d\n", t);
        }
}

static Lex_Loc parser_get_expr(Lex_Loc loc, Expr **result); // <-- entrypoint
static Lex_Loc parser_get_expr_assignment(Lex_Loc loc, Expr **result);
static Lex_Loc parser_get_expr_andexpr(Lex_Loc loc, Expr **result);
static Lex_Loc parser_get_expr_orexpr(Lex_Loc loc, Expr **result);
static Lex_Loc parser_get_expr_equality(Lex_Loc loc, Expr **result);
static Lex_Loc parser_get_expr_comparison(Lex_Loc loc, Expr **result);
static Lex_Loc parser_get_expr_term(Lex_Loc loc, Expr **result);
static Lex_Loc parser_get_expr_factor(Lex_Loc loc, Expr **result);
static Lex_Loc parser_get_expr_unary(Lex_Loc loc, Expr **result);
static Lex_Loc parser_get_expr_call(Lex_Loc loc, Expr **result);
static Lex_Loc parser_get_expr_group(Lex_Loc loc, Expr **result);
static Lex_Loc parser_get_expr_literal(Lex_Loc loc, Expr **result);

// - expr -> assignment
static Lex_Loc
parser_get_expr(Lex_Loc loc, Expr **result)
{
        BACKTRACE("loc (%d:%d), result %p", loc.number_of.line, loc.number_of.offset, result);
        return parser_get_expr_assignment(loc, result);
}

// - assignment -> IDENTIFIER "=" expr | andexpr
static Lex_Loc
parser_get_expr_assignment(Lex_Loc loc, Expr **result)
{
        BACKTRACE("loc (%d:%d), result %p", loc.number_of.line, loc.number_of.offset, result);
        Lexeme lex;
        if (lexer_consume_if_match_type(&loc, IDENTIFIER, &lex)) {
                lexer_expect_consume_and_get(&loc, EQUAL, error_buf, 1);
                panic("Whatever, assignment not yet implemented\n");
        }

        return parser_get_expr_andexpr(loc, result);
}

// - andexpr -> orexpr "&&" andexpr | orexpr
static Lex_Loc
parser_get_expr_andexpr(Lex_Loc loc, Expr **result)
{
        BACKTRACE("loc (%d:%d), result %p", loc.number_of.line, loc.number_of.offset, result);
        loc = parser_get_expr_orexpr(loc, result);

        Lexeme lex;
        if (lexer_consume_if_match_type(&loc, AND, &lex)) {
                loc = parser_get_expr_andexpr(loc, result);
                panic("Whatever, and expression not yet implemented\n");
        }

        return loc;
}

// - orexpr -> equality "||" orexpr | equality
static Lex_Loc
parser_get_expr_orexpr(Lex_Loc loc, Expr **result)
{
        BACKTRACE("loc (%d:%d), result %p", loc.number_of.line, loc.number_of.offset, result);
        loc = parser_get_expr_equality(loc, result);

        Lexeme lex;
        if (lexer_consume_if_match_type(&loc, OR, &lex)) {
                loc = parser_get_expr_orexpr(loc, result);
                panic("Whatever, or expression not yet implemented\n");
        }

        return loc;
}

// - equality -> comparison (("!=" | "==") comparison)*
static Lex_Loc
parser_get_expr_equality(Lex_Loc loc, Expr **result)
{
        BACKTRACE("loc (%d:%d), result %p", loc.number_of.line, loc.number_of.offset, result);
        loc = parser_get_expr_comparison(loc, result);

        Lexeme lex;
        while (lexer_consume_if_match_type(&loc, EQUAL_EQUAL, &lex) ||
               lexer_consume_if_match_type(&loc, BANG_EQUAL, &lex)) {
                loc = parser_get_expr_comparison(loc, result);
                panic("Whatever, eq/neq expression not yet implemented\n");
        }
        return loc;
}

// - comparison -> term ((">" | ">=" | "<" | "<=") term)*
static Lex_Loc
parser_get_expr_comparison(Lex_Loc loc, Expr **result)
{
        BACKTRACE("loc (%d:%d), result %p", loc.number_of.line, loc.number_of.offset, result);
        loc = parser_get_expr_term(loc, result);

        Lexeme lex;
        while (lexer_consume_if_match_type(&loc, GREATER, &lex) ||
               lexer_consume_if_match_type(&loc, GREATER_EQUAL, &lex) ||
               lexer_consume_if_match_type(&loc, LESS, &lex) ||
               lexer_consume_if_match_type(&loc, LESS_EQUAL, &lex)) {
                loc = parser_get_expr_term(loc, result);
                panic("Whatever, comparison expression not yet implemented\n");
        }
        return loc;
}

// - term -> factor (("-" | "+") factor)*
static Lex_Loc
parser_get_expr_term(Lex_Loc loc, Expr **result)
{
        BACKTRACE("loc (%d:%d), result %p", loc.number_of.line, loc.number_of.offset, result);
        loc = parser_get_expr_factor(loc, result);

        Lexeme lex;
        while (lexer_consume_if_match_type(&loc, MINUS, &lex) ||
               lexer_consume_if_match_type(&loc, PLUS, &lex)) {
                loc = parser_get_expr_factor(loc, result);
                panic("Whatever, minus/plus expression not yet implemented\n");
        }
        return loc;
}

// - factor -> unary (("/" | "\*") unary)*
static Lex_Loc
parser_get_expr_factor(Lex_Loc loc, Expr **result)
{
        BACKTRACE("loc (%d:%d), result %p", loc.number_of.line, loc.number_of.offset, result);
        loc = parser_get_expr_unary(loc, result);

        Lexeme lex;
        while (lexer_consume_if_match_type(&loc, SLASH, &lex) ||
               lexer_consume_if_match_type(&loc, STAR, &lex)) {
                loc = parser_get_expr_unary(loc, result);
                panic("Whatever, slash/star expression not yet implemented\n");
        }
        return loc;
}

// - unary -> ("!" | "-") unary | call
static Lex_Loc
parser_get_expr_unary(Lex_Loc loc, Expr **result)
{
        BACKTRACE("loc (%d:%d), result %p", loc.number_of.line, loc.number_of.offset, result);
        Lexeme lex;
        if (lexer_consume_if_match_type(&loc, BANG, &lex) ||
            lexer_consume_if_match_type(&loc, MINUS, &lex)) {
                loc = parser_get_expr_unary(loc, result);
                panic("Whatever, unary expression not yet implemented\n");
        }
        return parser_get_expr_call(loc, result);
}

// - call -> group "(" expr? ("," expr)* ")" | group
static Lex_Loc
parser_get_expr_call(Lex_Loc loc, Expr **result)
{
        BACKTRACE("loc (%d:%d), result %p", loc.number_of.line, loc.number_of.offset, result);
        loc = parser_get_expr_group(loc, result);
        Lexeme lex;
        if (lexer_consume_if_match_type(&loc, LPARENT, &lex)) {
                panic("Whatever, call expression not yet implemented\n");
                lexer_expect_consume_and_get(&loc, RPARENT, error_buf, 1);
        }
        return loc;
}

// - group -> "(" expr ")" | literal
static Lex_Loc
parser_get_expr_group(Lex_Loc loc, Expr **result)
{
        BACKTRACE("loc (%d:%d), result %p", loc.number_of.line, loc.number_of.offset, result);
        Lexeme lex;
        if (lexer_consume_if_match_type(&loc, LPARENT, &lex)) {
                loc = parser_get_expr(loc, result);
                lexer_expect_consume_and_get(&loc, RPARENT, error_buf, 1);
                panic("Whatever, group expression not yet implemented\n");
        }
        return parser_get_expr_literal(loc, result);
}

// - literal -> NUM | STR | "true" | "false" | IDENTIFIER
static Lex_Loc
parser_get_expr_literal(Lex_Loc loc, Expr **result)
{
        BACKTRACE("loc (%d:%d), result %p", loc.number_of.line, loc.number_of.offset, result);
        Lexeme lex;
        if (lexer_consume_if_match_type(&loc, INTEGER, &lex) ||
            lexer_consume_if_match_type(&loc, DECIMAL, &lex) ||
            lexer_consume_if_match_type(&loc, STRING, &lex) ||
            lexer_consume_if_match_type(&loc, FALSE, &lex) ||
            lexer_consume_if_match_type(&loc, TRUE, &lex) ||
            lexer_consume_if_match_type(&loc, IDENTIFIER, &lex)) {
                printf("Expression looks like a literal! (len %d) %.*s\n", lex.length, lex.length, lex.location.ptr_to.lexeme);
                *result = expr_new_literal(lex);
                return loc;
        }

        printf("Expected an expression, but this doesn't look like one:\n");
        lexer_report_loc(loc, 1);
        return loc;
}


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
static Lex_Loc compiler_stmt_get_pogram(Lex_Loc loc, Node **result);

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
Lex_Loc
compiler_stmt_get_pogram(Lex_Loc loc, Node **result)
{
        BACKTRACE("loc (%d:%d) node %p", loc.number_of.line, loc.number_of.offset, result);
        *result = node_new_program((Node_List) { 0 });

        // Weirdest while condition ever: I have to rewrite this
        Node *next = NULL;
        while ((loc = compiler_stmt_get_declaration(loc, &next), next)) {
                da_append(&(*result)->as.program.stmts, MEMDUP(*next));
                next = NULL;
        }
        return loc;
}

// declaration -> vardecl | funcdecl | stmt
Lex_Loc
compiler_stmt_get_declaration(Lex_Loc loc, Node **result)
{
        BACKTRACE("loc (%d:%d) node %p", loc.number_of.line, loc.number_of.offset, result);
        *result = NULL;
        if ((loc = compiler_stmt_get_vardecl(loc, result), !*result) &&
            (loc = compiler_stmt_get_funcdecl(loc, result), !*result) &&
            (loc = compiler_stmt_get_stmt(loc, result), !*result))
                report_error(loc);

        return loc;
}

// vardecl -> IDENTIFIER IDENTIFIER ("=" expr)? ";"
//            ^^ type ^^ ^^ name ^^
Lex_Loc
compiler_stmt_get_vardecl(Lex_Loc loc, Node **result)
{
        BACKTRACE("loc (%d:%d) node %p", loc.number_of.line, loc.number_of.offset, result);
        Lexeme lex;
        Lex_Loc loc0 = loc; // loc at start
        if (!lexer_consume_if_match_type(&loc, IDENTIFIER, &lex)) return loc0;
        const char *type = str_to_cstr(lex.location.ptr_to.lexeme, lex.length);

        if (!lexer_consume_if_match_type(&loc, IDENTIFIER, &lex)) return loc0;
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

        *result = node_new_vardecl(name, type, NULL);
        return loc;
}

// funcdecl -> IDENTIFIER IDENTIFIER "(" expr? ("," expr)* ")" block
Lex_Loc
compiler_stmt_get_funcdecl(Lex_Loc loc, Node **result)
{
        BACKTRACE("loc (%d:%d) node %p", loc.number_of.line, loc.number_of.offset, result);
        *result = NULL;
        return loc;
        __unused Node *n = node_new_funcdecl();
}

// stmt -> block | assert | exprstmt | if | return
Lex_Loc
compiler_stmt_get_stmt(Lex_Loc loc, Node **result)
{
        BACKTRACE("loc (%d:%d) node %p", loc.number_of.line, loc.number_of.offset, result);
        *result = NULL;
        if ((loc = compiler_stmt_get_block(loc, result), !*result) &&
            (loc = compiler_stmt_get_assert(loc, result), !*result) &&
            (loc = compiler_stmt_get_exprstmt(loc, result), !*result) &&
            (loc = compiler_stmt_get_if(loc, result), !*result) &&
            (loc = compiler_stmt_get_return(loc, result), !*result)) {
                report_error(loc);
        }
        return loc;
}

// if -> "if" "(" expr ")" declaration ("else" declaration)?
Lex_Loc
compiler_stmt_get_if(Lex_Loc loc, Node **result)
{
        BACKTRACE("loc (%d:%d) node %p", loc.number_of.line, loc.number_of.offset, result);
        *result = NULL;
        return loc;
        __unused Node *n = node_new_if();
}

// return -> "return" expr ";"
Lex_Loc
compiler_stmt_get_return(Lex_Loc loc, Node **result)
{
        BACKTRACE("loc (%d:%d) node %p", loc.number_of.line, loc.number_of.offset, result);
        *result = NULL;
        return loc;
        __unused Node *n = node_new_return();
}

// assert -> "assert" expr ";"
Lex_Loc
compiler_stmt_get_assert(Lex_Loc loc, Node **result)
{
        BACKTRACE("loc (%d:%d) node %p", loc.number_of.line, loc.number_of.offset, result);
        *result = NULL;
        return loc;
        __unused Node *n = node_new_assert();
}

// exprstmt -> expr ";"
Lex_Loc
compiler_stmt_get_exprstmt(Lex_Loc loc, Node **result)
{
        BACKTRACE("loc (%d:%d) node %p", loc.number_of.line, loc.number_of.offset, result);
        Expr *expr;
        loc = parser_get_expr(loc, &expr);
        if (!expr) {
                panic("Expected expression but something goes wrong. Error no yet implemented\n");
        }
        *result = node_new_exprstmt(expr);

        Lexeme lex;
        if (!lexer_consume_if_match_type(&loc, SEMICOLON, &lex)) {
                // this is the next lexeme start, It's better the current end
                // but this is not implemented so let's keep it as is
                printf("Don't forget your semicolons! Before\n");
                lexer_report_loc(loc, 1);
        }

        return loc;
}

// block -> "{" (stmt ";")* "}"
Lex_Loc
compiler_stmt_get_block(Lex_Loc loc, Node **result)
{
        BACKTRACE("loc (%d:%d) node %p", loc.number_of.line, loc.number_of.offset, result);
        *result = NULL;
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
parser_print_ast(Node *root)
{
        static int indent  = 0;
        static int ind_inc = 2;
        if (root == NULL) return;

        switch (root->type) {
        case STMT_PROGRAM:
                printf($I "[PROGRAM]", $S);
                da_foreach(stmt, root->as.program.stmts)
                {
                        NEST(SELF(*stmt));
                }
                break;

        case STMT_VARDECL:
        case STMT_DECLARATION:
        case STMT_FUNCDECL:
        case STMT_STMT:
        case STMT_IF:
        case STMT_RETURN:
        case STMT_ASSERT:
        case STMT_EXPRSTMT:
        case STMT_BLOCK:
        case NODE_NOT_ASSIGNED:
        case NODE_INVALID:
        default:
                panic("Branch %s not implemented\n",
                      parser_node_type_repr(root->type));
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
                panic("Jumped to error recovery but it's no yet implemented\n");
        }

        Node *root = NULL;
        if (end_loc) {
                *end_loc = compiler_stmt_get_pogram(loc, &root);
        } else {
                compiler_stmt_get_pogram(loc, &root);
        }

        return root;
}
