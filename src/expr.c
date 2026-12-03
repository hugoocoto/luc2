#include "expr.h"
#include "colors.h"
#include "lexer.h"
#include <assert.h>
#include <setjmp.h>

extern jmp_buf error_buf;

#define LOE_DEFINE_EXPR_NEW_BY_TYPE(upper, lower, ...)                       \
        static __unused Expr *expr_new_##lower(FUNCTION_PARAMS(__VA_ARGS__)) \
        {                                                                    \
                Expr *expr = calloc(1, sizeof(Expr));                        \
                expr->type = upper;                                          \
                EXPR_ASSIGNMENTS_FROM_PARAMS(upper, lower, __VA_ARGS__);     \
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

static Lex_Loc expr_get_assignment(Lex_Loc loc, Expr **result);
static Lex_Loc expr_get_andexpr(Lex_Loc loc, Expr **result);
static Lex_Loc expr_get_orexpr(Lex_Loc loc, Expr **result);
static Lex_Loc expr_get_equality(Lex_Loc loc, Expr **result);
static Lex_Loc expr_get_comparison(Lex_Loc loc, Expr **result);
static Lex_Loc expr_get_term(Lex_Loc loc, Expr **result);
static Lex_Loc expr_get_factor(Lex_Loc loc, Expr **result);
static Lex_Loc expr_get_unary(Lex_Loc loc, Expr **result);
static Lex_Loc expr_get_call(Lex_Loc loc, Expr **result);
static Lex_Loc expr_get_group(Lex_Loc loc, Expr **result);
static Lex_Loc expr_get_literal(Lex_Loc loc, Expr **result);

// - expr -> assignment
Lex_Loc
parser_get_expr(Lex_Loc loc, Expr **result)
{
        *result = NULL;
        BACKTRACE("loc (%d:%d), result %p", loc.number_of.line, loc.number_of.offset, result);
        return expr_get_assignment(loc, result);
}

// - assignment -> IDENTIFIER "=" expr | andexpr
static Lex_Loc
expr_get_assignment(Lex_Loc loc, Expr **result)
{
        BACKTRACE("loc (%d:%d), result %p", loc.number_of.line, loc.number_of.offset, result);
        Lexeme lex;
        if (lexer_consume_if_match_type(&loc, IDENTIFIER, &lex)) {
                lexer_expect_consume_and_get(&loc, EQUAL, error_buf, 1);
                panic("Whatever, assignment not yet implemented\n");
        }

        return expr_get_andexpr(loc, result);
}

// - andexpr -> orexpr "&&" andexpr | orexpr
static Lex_Loc
expr_get_andexpr(Lex_Loc loc, Expr **result)
{
        BACKTRACE("loc (%d:%d), result %p", loc.number_of.line, loc.number_of.offset, result);
        loc = expr_get_orexpr(loc, result);

        Lexeme lex;
        if (lexer_consume_if_match_type(&loc, AND, &lex)) {
                loc = expr_get_andexpr(loc, result);
                panic("Whatever, and expression not yet implemented\n");
        }

        return loc;
}

// - orexpr -> equality "||" orexpr | equality
static Lex_Loc
expr_get_orexpr(Lex_Loc loc, Expr **result)
{
        BACKTRACE("loc (%d:%d), result %p", loc.number_of.line, loc.number_of.offset, result);
        loc = expr_get_equality(loc, result);

        Lexeme lex;
        if (lexer_consume_if_match_type(&loc, OR, &lex)) {
                loc = expr_get_orexpr(loc, result);
                panic("Whatever, or expression not yet implemented\n");
        }

        return loc;
}

// - equality -> comparison (("!=" | "==") comparison)*
static Lex_Loc
expr_get_equality(Lex_Loc loc, Expr **result)
{
        BACKTRACE("loc (%d:%d), result %p", loc.number_of.line, loc.number_of.offset, result);
        loc = expr_get_comparison(loc, result);

        Lexeme lex;
        while (lexer_consume_if_match_type(&loc, EQUAL_EQUAL, &lex) ||
               lexer_consume_if_match_type(&loc, BANG_EQUAL, &lex)) {
                loc = expr_get_comparison(loc, result);
                panic("Whatever, eq/neq expression not yet implemented\n");
        }
        return loc;
}

// - comparison -> term ((">" | ">=" | "<" | "<=") term)*
static Lex_Loc
expr_get_comparison(Lex_Loc loc, Expr **result)
{
        BACKTRACE("loc (%d:%d), result %p", loc.number_of.line, loc.number_of.offset, result);
        loc = expr_get_term(loc, result);

        Lexeme lex;
        while (lexer_consume_if_match_type(&loc, GREATER, &lex) ||
               lexer_consume_if_match_type(&loc, GREATER_EQUAL, &lex) ||
               lexer_consume_if_match_type(&loc, LESS, &lex) ||
               lexer_consume_if_match_type(&loc, LESS_EQUAL, &lex)) {
                loc = expr_get_term(loc, result);
                panic("Whatever, comparison expression not yet implemented\n");
        }
        return loc;
}

// - term -> factor (("-" | "+") factor)*
static Lex_Loc
expr_get_term(Lex_Loc loc, Expr **result)
{
        BACKTRACE("loc (%d:%d), result %p", loc.number_of.line, loc.number_of.offset, result);
        loc = expr_get_factor(loc, result);

        Lexeme lex;
        while (lexer_consume_if_match_type(&loc, MINUS, &lex) ||
               lexer_consume_if_match_type(&loc, PLUS, &lex)) {
                loc = expr_get_factor(loc, result);
                panic("Whatever, minus/plus expression not yet implemented\n");
        }
        return loc;
}

// - factor -> unary (("/" | "\*") unary)*
static Lex_Loc
expr_get_factor(Lex_Loc loc, Expr **result)
{
        BACKTRACE("loc (%d:%d), result %p", loc.number_of.line, loc.number_of.offset, result);
        loc = expr_get_unary(loc, result);

        Lexeme lex;
        while (lexer_consume_if_match_type(&loc, SLASH, &lex) ||
               lexer_consume_if_match_type(&loc, STAR, &lex)) {
                loc = expr_get_unary(loc, result);
                panic("Whatever, slash/star expression not yet implemented\n");
        }
        return loc;
}

// - unary -> ("!" | "-") unary | call
static Lex_Loc
expr_get_unary(Lex_Loc loc, Expr **result)
{
        BACKTRACE("loc (%d:%d), result %p", loc.number_of.line, loc.number_of.offset, result);
        Lexeme lex;
        if (lexer_consume_if_match_type(&loc, BANG, &lex) ||
            lexer_consume_if_match_type(&loc, MINUS, &lex)) {
                loc = expr_get_unary(loc, result);
                panic("Whatever, unary expression not yet implemented\n");
        }
        return expr_get_call(loc, result);
}

// - call -> group "(" expr? ("," expr)* ")" | group
static Lex_Loc
expr_get_call(Lex_Loc loc, Expr **result)
{
        BACKTRACE("loc (%d:%d), result %p", loc.number_of.line, loc.number_of.offset, result);
        loc = expr_get_group(loc, result);
        Lexeme lex;
        if (lexer_consume_if_match_type(&loc, LPARENT, &lex)) {
                panic("Whatever, call expression not yet implemented\n");
                lexer_expect_consume_and_get(&loc, RPARENT, error_buf, 1);
        }
        return loc;
}

// - group -> "(" expr ")" | literal
static Lex_Loc
expr_get_group(Lex_Loc loc, Expr **result)
{
        BACKTRACE("loc (%d:%d), result %p", loc.number_of.line, loc.number_of.offset, result);
        Lexeme lex;
        if (lexer_consume_if_match_type(&loc, LPARENT, &lex)) {
                loc = parser_get_expr(loc, result);
                lexer_expect_consume_and_get(&loc, RPARENT, error_buf, 1);
                panic("Whatever, group expression not yet implemented\n");
        }
        return expr_get_literal(loc, result);
}

// - literal -> NUM | STR | "true" | "false" | IDENTIFIER
static Lex_Loc
expr_get_literal(Lex_Loc loc, Expr **result)
{
        BACKTRACE("loc (%d:%d), result %p", loc.number_of.line, loc.number_of.offset, result);
        Lexeme lex;
        if (lexer_consume_if_match_type(&loc, INTEGER, &lex) ||
            lexer_consume_if_match_type(&loc, DECIMAL, &lex) ||
            lexer_consume_if_match_type(&loc, STRING, &lex) ||
            lexer_consume_if_match_type(&loc, FALSE, &lex) ||
            lexer_consume_if_match_type(&loc, TRUE, &lex) ||
            lexer_consume_if_match_type(&loc, IDENTIFIER, &lex)) {
                *result = expr_new_literal(lex);
                return loc;
        }

        error("Expected an expression, but this doesn't look like one:\n");
        lexer_report_loc(loc, 1);
        return loc;
}

void
expr_print(Expr *self)
{
        if (self == NULL) return;
        switch (self->type) {
        case LITERAL:
                fprintf(stdout, "LITERAL '%.*s' %s",
                        self->as.literal.value.length,
                        self->as.literal.value.location.ptr_to.lexeme,
                        lexer_lexeme_type_repr(self->as.literal.value.type));
                break;

        case ASSIGNMENT:
        case ANDEXPR:
        case OREXPR:
        case EQUALITY:
        case COMPARISON:
        case TERM:
        case FACTOR:
        case UNARY:
        case CALL:
        case GROUP:
        case EXPR_NOT_ASSIGNED:
        case EXPR_INVALID:
        default:
                panic("Branch %s not implemented\n",
                      parser_expr_type_repr(self->type));
        }
}
