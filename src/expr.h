#ifndef EXPR_H_
#define EXPR_H_

#include "helpers.h"
#include "lexer.h"

typedef struct Expr Expr;
typedef DA(Expr *) List_of_Expr;

/* The aim is to move almost all statements to here so they are expressions too.
 * For example if/else, block, declarations... So it improves usability
 */

#define LIST_OF_EXPRESSIONS(X)                                          \
        X(ASSIGNMENT, assignment, Lexeme, lhs, Expr *, rhs)             \
        X(ANDEXPR, andexpr, Expr *, lhs, Expr *, rhs)                   \
        X(OREXPR, orexpr, Expr *, lhs, Expr *, rhs)                     \
        X(EQUALITY, equality, Lexeme, op, Expr *, lhs, Expr *, rhs)     \
        X(COMPARISON, comparison, Lexeme, op, Expr *, lhs, Expr *, rhs) \
        X(TERM, term, Lexeme, op, Expr *, lhs, Expr *, rhs)             \
        X(FACTOR, factor, Lexeme, op, Expr *, lhs, Expr *, rhs)         \
        X(UNARY, unary, Lexeme, op, Expr *, rhs)                        \
        X(CALL, call, Expr *, name, List_of_Expr, params)               \
        X(GROUP, group, Expr *, inner)                                  \
        X(LITERAL, literal, Lexeme, value)

// getters
#define LOE_GET_NAME(name, ...) name
#define LOE_GET_NAME_AS_STR(name, ...) #name

#define LOE_TO_ENUM_NAME(...) LOE_GET_NAME(__VA_ARGS__),

#define LOE_TO_STRUCT_OF_PARAMS(name, struct_name, ...) \
        __VA_OPT__(struct { STRUCT_VALUES(__VA_ARGS__) } struct_name;)

// pairs `type, value` to `type value;`
#define STRUCT_VALUES(...) __VA_OPT__(EVAL(STRUCT_VALUES_INNER(__VA_ARGS__)))
#define STRUCT_VALUES_INNER(a, b, ...) \
        a b;                           \
        __VA_OPT__(OBSTRUCT(STRUCT_VALUES_INDIRECT)()(__VA_ARGS__))
#define STRUCT_VALUES_INDIRECT() STRUCT_VALUES_INNER

// pairs `type, value` to `type value,`
#define FUNCTION_PARAMS(...) __VA_OPT__(EVAL(FUNCTION_PARAMS_INNER(__VA_ARGS__)))
#define FUNCTION_PARAMS_INNER(a, b, ...)                                        \
        __unused a b /* in the future maybe I want to remove the unused skip */ \
        __VA_OPT__(, OBSTRUCT(FUNCTION_PARAMS_INDIRECT)()(__VA_ARGS__))
#define FUNCTION_PARAMS_INDIRECT() FUNCTION_PARAMS_INNER

#define EXPR_ASSIGNMENTS_FROM_PARAMS(u, l, ...) __VA_OPT__(EVAL(EXPR_ASSIGNMENTS_FROM_PARAMS_INNER(u, l, __VA_ARGS__)))
#define EXPR_ASSIGNMENTS_FROM_PARAMS_INNER(u, l, a, b, ...)                          \
        expr->as.l.b = b; /* in the future maybe I want to remove the unused skip */ \
        __VA_OPT__(OBSTRUCT(EXPR_ASSIGNMENTS_FROM_PARAMS_INDIRECT)()(u, l, __VA_ARGS__))
#define EXPR_ASSIGNMENTS_FROM_PARAMS_INDIRECT() EXPR_ASSIGNMENTS_FROM_PARAMS_INNER

#define LOE_NAME_TO_SWITCH_CASE_THEN_REPR(...) \
        case LOE_GET_NAME(__VA_ARGS__): return LOE_GET_NAME_AS_STR(__VA_ARGS__);

typedef enum Expr_Type {
        EXPR_NOT_ASSIGNED = 0,
        LIST_OF_EXPRESSIONS(LOE_TO_ENUM_NAME)
        EXPR_INVALID,
} Expr_Type;

struct Expr {
        Expr_Type type;
        union {
                LIST_OF_EXPRESSIONS(LOE_TO_STRUCT_OF_PARAMS)
        } as;
};

// Return the location after the expression *result or *resut==NULL if there
// isn't a expression in loc.
PUBLIC_API Lex_Loc expr_get(Lex_Loc loc, Expr **result);

// Print like printf("...") without newline so you can embed it
PUBLIC_API void expr_print(Expr *);

// Get a constant string representation of the type t.
PUBLIC_API char *expr_type_repr(Expr_Type t);

#endif // !EXPR_H_
