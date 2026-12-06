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
        return expr_get_assignment(loc, result);
}

// - assignment -> IDENTIFIER "=" expr | andexpr
static Lex_Loc
expr_get_assignment(Lex_Loc loc, Expr **result)
{
        Lexeme lhs;
        Expr *rhs    = NULL;
        Lex_Loc loc0 = loc;
        if (lexer_consume_if_match_type(&loc, IDENTIFIER, &lhs)) {
                if (!lexer_consume_if_match_type(&loc, EQUAL, NULL)) {
                        // start with IDENTIFIER but has no EQUAL
                        return expr_get_andexpr(loc0, result);
                }
                loc = parser_get_expr(loc, &rhs);
                if (rhs == NULL) {
                        Lexeme lex = lexer_get(loc);
                        error("Expected expression, but '%.*s' found\n",
                              lex.length, lex.location.ptr_to.lexeme);
                        lexer_report_loc(lex.location, lex.length);
                        longjmp(error_buf, 1);
                }
                *result = expr_new_assignment(lhs, rhs);
                return loc;
        }
        return expr_get_andexpr(loc, result);
}

// - andexpr -> orexpr "&&" andexpr | orexpr
static Lex_Loc
expr_get_andexpr(Lex_Loc loc, Expr **result)
{
        Lexeme lex;
        Expr *rhs = NULL;
        loc       = expr_get_orexpr(loc, result);
        if (lexer_consume_if_match_type(&loc, AND, &lex)) {
                loc = expr_get_andexpr(loc, &rhs);
                if (rhs == NULL) {
                        Lexeme lex = lexer_get(loc);
                        error("Expected expression, but '%.*s' found\n",
                              lex.length, lex.location.ptr_to.lexeme);
                        lexer_report_loc(lex.location, lex.length);
                        longjmp(error_buf, 1);
                }
                *result = expr_new_andexpr(*result, rhs);
                return loc;
        }

        return loc;
}

// - orexpr -> equality "||" orexpr | equality
static Lex_Loc
expr_get_orexpr(Lex_Loc loc, Expr **result)
{
        Lexeme lex;
        Expr *rhs = NULL;
        loc       = expr_get_equality(loc, result);
        if (lexer_consume_if_match_type(&loc, OR, &lex)) {
                loc = expr_get_orexpr(loc, &rhs);
                if (rhs == NULL) {
                        Lexeme lex = lexer_get(loc);
                        error("Expected expression, but '%.*s' found\n",
                              lex.length, lex.location.ptr_to.lexeme);
                        lexer_report_loc(lex.location, lex.length);
                        longjmp(error_buf, 1);
                }
                *result = expr_new_orexpr(*result, rhs);
        }
        return loc;
}

// - equality -> comparison (("!=" | "==") comparison)*
static Lex_Loc
expr_get_equality(Lex_Loc loc, Expr **result)
{
        Lexeme lex;
        Expr *rhs = NULL;
        loc       = expr_get_comparison(loc, result);
        while (lexer_consume_if_match_type(&loc, EQUAL_EQUAL, &lex) ||
               lexer_consume_if_match_type(&loc, BANG_EQUAL, &lex)) {
                loc = expr_get_comparison(loc, &rhs);
                if (rhs == NULL) {
                        Lexeme lex = lexer_get(loc);
                        error("Expected expression, but '%.*s' found\n",
                              lex.length, lex.location.ptr_to.lexeme);
                        lexer_report_loc(lex.location, lex.length);
                        longjmp(error_buf, 1);
                }
                // is this correct? Maybe not but unsure. I don't want to think
                // at this time on the night.
                *result = expr_new_equality(lex, *result, rhs);
        }
        return loc;
}

// - comparison -> term ((">" | ">=" | "<" | "<=") term)*
static Lex_Loc
expr_get_comparison(Lex_Loc loc, Expr **result)
{
        Lexeme lex;
        Expr *rhs = NULL;
        loc       = expr_get_term(loc, result);
        while (lexer_consume_if_match_type(&loc, GREATER, &lex) ||
               lexer_consume_if_match_type(&loc, GREATER_EQUAL, &lex) ||
               lexer_consume_if_match_type(&loc, LESS, &lex) ||
               lexer_consume_if_match_type(&loc, LESS_EQUAL, &lex)) {
                loc = expr_get_comparison(loc, &rhs);
                if (rhs == NULL) {
                        Lexeme lex = lexer_get(loc);
                        error("Expected expression, but '%.*s' found\n",
                              lex.length, lex.location.ptr_to.lexeme);
                        lexer_report_loc(lex.location, lex.length);
                        longjmp(error_buf, 1);
                }
                *result = expr_new_comparison(lex, *result, rhs);
        }
        return loc;
}

// - term -> factor (("-" | "+") term)*
static Lex_Loc
expr_get_term(Lex_Loc loc, Expr **result)
{
        Lexeme lex;
        Expr *rhs = NULL;
        loc       = expr_get_factor(loc, result);
        while (lexer_consume_if_match_type(&loc, MINUS, &lex) ||
               lexer_consume_if_match_type(&loc, PLUS, &lex)) {
                loc = expr_get_term(loc, &rhs);
                if (rhs == NULL) {
                        Lexeme lex = lexer_get(loc);
                        error("Expected expression, but '%.*s' found\n",
                              lex.length, lex.location.ptr_to.lexeme);
                        lexer_report_loc(lex.location, lex.length);
                        longjmp(error_buf, 1);
                }
                *result = expr_new_term(lex, *result, rhs);
                return loc;
        }
        return loc;
}

// - factor -> unary (("/" | "*") factor)*
static Lex_Loc
expr_get_factor(Lex_Loc loc, Expr **result)
{
        Lexeme lex;
        Expr *rhs = NULL;
        loc       = expr_get_unary(loc, result);
        while (lexer_consume_if_match_type(&loc, SLASH, &lex) ||
               lexer_consume_if_match_type(&loc, STAR, &lex)) {
                loc = expr_get_factor(loc, &rhs);
                if (rhs == NULL) {
                        Lexeme lex = lexer_get(loc);
                        error("Expected expression, but '%.*s' found\n",
                              lex.length, lex.location.ptr_to.lexeme);
                        lexer_report_loc(lex.location, lex.length);
                        longjmp(error_buf, 1);
                }
                *result = expr_new_factor(lex, *result, rhs);
                return loc;
        }
        return loc;
}

// - unary -> ("!" | "-") unary | call
static Lex_Loc
expr_get_unary(Lex_Loc loc, Expr **result)
{
        Lexeme lex;
        if (lexer_consume_if_match_type(&loc, BANG, &lex) ||
            lexer_consume_if_match_type(&loc, MINUS, &lex)) {
                loc = expr_get_unary(loc, result);
                if (*result == NULL) {
                        Lexeme lex = lexer_get(loc);
                        error("Expected expression, but '%.*s' found\n",
                              lex.length, lex.location.ptr_to.lexeme);
                        lexer_report_loc(lex.location, lex.length);
                        longjmp(error_buf, 1);
                }
                *result = expr_new_unary(lex, *result);
                return loc;
        }
        return expr_get_call(loc, result);
}

// - call -> group "(" expr? ("," expr)* ")" | group
// Can't I return a function and call it? so a()(). Maybe it's a bad idea
static Lex_Loc
expr_get_call(Lex_Loc loc, Expr **result)
{
        loc = expr_get_group(loc, result);

        // why????????
        if (*result == NULL) {
                return loc;
        }

        if (lexer_consume_if_match_type(&loc, LPARENT, NULL)) {
                Expr *param;
                *result = expr_new_call(*result, (List_of_Expr) { 0 });
                do {
                        param = NULL;
                        loc   = parser_get_expr(loc, &param);
                        if (param) da_append(&(*result)->as.call.params, param);
                        if (!lexer_consume_if_match_type(&loc, COMMA, NULL) &&
                            !lexer_match_type(loc, RPARENT, NULL)) {
                                Lexeme lex = lexer_get(loc);
                                error("Expected expression, but '%.*s' found\n",
                                      lex.length, lex.location.ptr_to.lexeme);
                                lexer_report_loc(lex.location, lex.length);
                                longjmp(error_buf, 1);
                        }
                } while (param);
                lexer_expect_consume_and_get(&loc, RPARENT, error_buf, 1);
        }
        return loc;
}

// - group -> "(" expr ")" | literal
static Lex_Loc
expr_get_group(Lex_Loc loc, Expr **result)
{
        if (lexer_consume_if_match_type(&loc, LPARENT, NULL)) {
                loc = parser_get_expr(loc, result);
                if (*result == NULL) {
                        Lexeme lex = lexer_get(loc);
                        error("Expected expression, but '%.*s' found\n",
                              lex.length, lex.location.ptr_to.lexeme);
                        lexer_report_loc(lex.location, lex.length);
                        longjmp(error_buf, 1);
                }
                lexer_expect_consume_and_get(&loc, RPARENT, error_buf, 1);
                *result = expr_new_group(*result);
                return loc;
        }
        return expr_get_literal(loc, result);
}

// - literal -> NUM | STR | "true" | "false" | IDENTIFIER
static Lex_Loc
expr_get_literal(Lex_Loc loc, Expr **result)
{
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
        return loc;
}

#define OPEN(x, ...) fprintf(stdout, COLOR(FG(PURPLE)) x COLOR(RESET) "( ", ##__VA_ARGS__);
#define CLOSE() fprintf(stdout, " )");

void
expr_print(Expr *self)
{
        if (self == NULL) return;
        switch (self->type) {
        case LITERAL:
                OPEN("%s", lexer_lexeme_type_repr(self->as.literal.value.type));
                fprintf(stdout, COLOR(FG(RED)) "%.*s" COLOR(RESET),
                        self->as.literal.value.length,
                        self->as.literal.value.location.ptr_to.lexeme);
                CLOSE();
                break;

        case FACTOR:
                OPEN("FACTOR");
                expr_print(self->as.factor.lhs);
                fprintf(stdout, " %.*s ", self->as.factor.op.length,
                        self->as.factor.op.location.ptr_to.lexeme);
                expr_print(self->as.factor.rhs);
                CLOSE();
                break;

        case TERM:
                OPEN("TERM");
                expr_print(self->as.term.lhs);
                fprintf(stdout, " %.*s ", self->as.term.op.length,
                        self->as.term.op.location.ptr_to.lexeme);
                expr_print(self->as.term.rhs);
                CLOSE();
                break;

        case UNARY:
                OPEN("UNARY");
                fprintf(stdout, "%.*s ", self->as.unary.op.length,
                        self->as.unary.op.location.ptr_to.lexeme);
                expr_print(self->as.unary.rhs);
                CLOSE();
                break;

        case EQUALITY:
                OPEN("EQ");
                expr_print(self->as.equality.lhs);
                fprintf(stdout, " %.*s ", self->as.equality.op.length,
                        self->as.equality.op.location.ptr_to.lexeme);
                expr_print(self->as.equality.rhs);
                CLOSE();
                break;

        case COMPARISON:
                OPEN("COMP");
                expr_print(self->as.comparison.lhs);
                fprintf(stdout, " %.*s ", self->as.comparison.op.length,
                        self->as.comparison.op.location.ptr_to.lexeme);
                expr_print(self->as.comparison.rhs);
                CLOSE();
                break;

        case ANDEXPR:
                OPEN("AND");
                expr_print(self->as.andexpr.lhs);
                fprintf(stdout, " and ");
                expr_print(self->as.andexpr.rhs);
                CLOSE();
                break;

        case OREXPR:
                OPEN("OR");
                expr_print(self->as.orexpr.lhs);
                fprintf(stdout, " or ");
                expr_print(self->as.orexpr.rhs);
                CLOSE();
                break;

        case GROUP:
                OPEN("GROUP");
                expr_print(self->as.group.inner);
                CLOSE();
                break;

        case ASSIGNMENT:
                OPEN("ASSIGN");
                fprintf(stdout, "%.*s = ",
                        self->as.assignment.lhs.length,
                        self->as.assignment.lhs.location.ptr_to.lexeme);
                expr_print(self->as.assignment.rhs);
                CLOSE();
                break;

        case CALL:
                OPEN("CALL");
                expr_print(self->as.call.name);
                fprintf(stdout, " params ( ");
                da_foreach(param, self->as.call.params)
                {
                        expr_print(*param);
                        if (da_index(param, &self->as.call.params) <
                            self->as.call.params.count - 1) {
                                fprintf(stdout, ", ");
                        }
                }
                fprintf(stdout, " )");
                CLOSE();
                break;

        case EXPR_NOT_ASSIGNED:
        case EXPR_INVALID:
        default:
                panic("Branch %s not implemented\n",
                      parser_expr_type_repr(self->type));
        }
}
