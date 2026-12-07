#ifndef COMPILER_H_
#define COMPILER_H_

#include "expr.h"
#include "helpers.h"
#include "lexer.h"
#include "symbol_tables.h"

typedef DA(struct Node *) Node_List;

#define LIST_OF_NODES(X)                                                                \
        X(STMT_PROGRAM, program, Node_List, stmts)                                      \
        X(STMT_DECLARATION, declaration)                                                \
        X(STMT_VARDECL, vardecl, const char *, name, const char *, type, Expr *, value) \
        X(STMT_FUNCDECL, funcdecl)                                                      \
        X(STMT_STMT, stmt)                                                              \
        X(STMT_IF, if)                                                                  \
        X(STMT_RETURN, return)                                                          \
        X(STMT_ASSERT, assert)                                                          \
        X(STMT_EXPRSTMT, exprstmt, Expr *, value)                                       \
        X(STMT_BLOCK, block)


// getters
#define LON_GET_NAME(name, ...) name
#define LON_GET_NAME_AS_STR(name, ...) #name

#define LON_TO_ENUM_NAME(...) LON_GET_NAME(__VA_ARGS__),

#define LON_TO_STRUCT_OF_PARAMS(name, struct_name, ...) \
        __VA_OPT__(struct { STRUCT_VALUES(__VA_ARGS__) } struct_name;)

// pairs `type, value` to `type value;`
#define STRUCT_VALUES(...) __VA_OPT__(EVAL(STRUCT_VALUES_INNER(__VA_ARGS__)))
#define STRUCT_VALUES_INNER(a, b, ...) \
        a b;                           \
        __VA_OPT__(OBSTRUCT(STRUCT_VALUES_INDIRECT)()(__VA_ARGS__))
#define STRUCT_VALUES_INDIRECT() STRUCT_VALUES_INNER

// pairs `type, value` to `type value,`
#define FUNCTION_PARAMS_START_WITH_COMMA(...) __VA_OPT__(, EVAL(FUNCTION_PARAMS_INNER(__VA_ARGS__)))
#define FUNCTION_PARAMS(...) __VA_OPT__(EVAL(FUNCTION_PARAMS_INNER(__VA_ARGS__)))
#define FUNCTION_PARAMS_INNER(a, b, ...)                                        \
        __unused a b /* in the future maybe I want to remove the unused skip */ \
        __VA_OPT__(, OBSTRUCT(FUNCTION_PARAMS_INDIRECT)()(__VA_ARGS__))
#define FUNCTION_PARAMS_INDIRECT() FUNCTION_PARAMS_INNER


#define ASSIGNMENTS_FROM_PARAMS(u, l, ...) __VA_OPT__(EVAL(ASSIGNMENTS_FROM_PARAMS_INNER(u, l, __VA_ARGS__)))
#define ASSIGNMENTS_FROM_PARAMS_INNER(u, l, a, b, ...)                               \
        node->as.l.b = b; /* in the future maybe I want to remove the unused skip */ \
        __VA_OPT__(OBSTRUCT(ASSIGNMENTS_FROM_PARAMS_INDIRECT)()(u, l, __VA_ARGS__))
#define ASSIGNMENTS_FROM_PARAMS_INDIRECT() ASSIGNMENTS_FROM_PARAMS_INNER

#define LON_TO_FUNCTION_ARGS_START_WITH_COMMA(u, l, ...) __VA_OPT__(, EVAL(LON_TO_FUNCTION_ARGS_INNER(u, l, __VA_ARGS__)))
#define LON_TO_FUNCTION_ARGS(u, l, ...) __VA_OPT__(EVAL(LON_TO_FUNCTION_ARGS_INNER(u, l, __VA_ARGS__)))
#define LON_TO_FUNCTION_ARGS_INNER(u, l, a, b, ...)                             \
        node->as.l.b /* in the future maybe I want to remove the unused skip */ \
        __VA_OPT__(, OBSTRUCT(LON_TO_FUNCTION_ARGS_INDIRECT)()(u, l, __VA_ARGS__))
#define LON_TO_FUNCTION_ARGS_INDIRECT() LON_TO_FUNCTION_ARGS_INNER

#define LON_NAME_TO_SWITCH_CASE_THEN_REPR(...) \
        case LON_GET_NAME(__VA_ARGS__): return LON_GET_NAME_AS_STR(__VA_ARGS__);

typedef struct Node Node;

typedef enum Node_Type {
        NODE_NOT_ASSIGNED = 0,
        LIST_OF_NODES(LON_TO_ENUM_NAME)
        NODE_INVALID,
} Node_Type;

struct Node {
        Node_Type type;
        struct {
                // NOTE FOR MY-FUTURE-SELF: this might break if
                // instead of `type, name` you write `type name`
                // check this instead of rewrite all the macros
                LIST_OF_NODES(LON_TO_STRUCT_OF_PARAMS)
        } as;
};

Node *parser_start(Lex_Loc loc, Lex_Loc *end_loc);
void parser_print_ast(Node *root);
char *parser_node_type_repr(Node_Type t);

#endif // !COMPILER_H_
