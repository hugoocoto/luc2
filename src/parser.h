#ifndef PARSER_H_
#define PARSER_H_

#include "lexer.h"
#include <stdio.h>

#include "macro_recursion.h"
#include "separated_file_because_clang_format_breaks_on_this.h"

#define LIST_OF_NODES(X)     \
        X(PROGRAM)           \
        X(LIT, Token, value) \
        X(SUM, struct Ast *, lhs, struct Ast *, rhs)

#define AST_STRUCT_BRANCH(...)                                         \
        struct {                                                       \
                __VA_OPT__(EVAL(AST_STRUCT_BRANCH_INNER(__VA_ARGS__))) \
        }
#define AST_STRUCT_BRANCH_INNER(a, b, ...) \
        a b;                               \
        __VA_OPT__(OBSTRUCT(AST_STRUCT_BRANCH_INDIRECT)()(__VA_ARGS__))
#define AST_STRUCT_BRANCH_INDIRECT() AST_STRUCT_BRANCH_INNER

#define TOKEN_TYPE_CONTENT_FROM_PAIRS(name, ...) __VA_OPT__(STRUCT_FROM_PAIRS(__VA_ARGS__) name;)

#define NODE_TYPE_FROM_NAME(name, ...) NODE_TYPE_##name,
#define NODE_BRANCHES(name, ...) __VA_OPT__(AST_STRUCT_BRANCH(__VA_ARGS__) name;)

typedef struct Ast {
        enum Ast_Type {
                NODE_TYPE_UNSET = 0,
                LIST_OF_NODES(NODE_TYPE_FROM_NAME) NODE_TYPE_LEN,
        } type;
        union {
                LIST_OF_NODES(NODE_BRANCHES)
        } as;
        struct Ast *next;
} Ast;

void parse(FILE *in);

#endif // !PARSER_H_
