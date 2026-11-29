#ifndef TOKEN_H_
#define TOKEN_H_ 1

#include "macro_recursion.h"

// ---------------------------------------------------------------------
// List of tokens: change this auto generates the parser at compile time
// ---------------------------------------------------------------------

#define LIST_OF_TOKENS(X)      \
        X(NUMBER, long, value) \
        X(PLUS)                \
        X(MINUS)               \
        X(STAR)                \
        X(SLASH)               \
        X(EOF)

// ---------------------------------------------------------------------

#define TOKEN_TYPE_FROM_NAME(name, ...) TOK_TYPE_##name,

#include "separated_file_because_clang_format_breaks_on_this.h"

#define STRUCT_FROM_PAIRS(...)                                         \
        struct {                                                       \
                __VA_OPT__(EVAL(STRUCT_FROM_PAIRS_INNER(__VA_ARGS__))) \
        }
#define STRUCT_FROM_PAIRS_INNER(a, b, ...) \
        a b;                               \
        __VA_OPT__(OBSTRUCT(STRUCT_FROM_PAIRS_INDIRECT)()(__VA_ARGS__))
#define STRUCT_FROM_PAIRS_INDIRECT() STRUCT_FROM_PAIRS_INNER

#define TOKEN_TYPE_CONTENT_FROM_PAIRS(name, ...) __VA_OPT__(STRUCT_FROM_PAIRS(__VA_ARGS__) name;)

typedef struct Token {
        enum Token_Type {
                TOK_TYPE_UNSET = 0,
                LIST_OF_TOKENS(TOKEN_TYPE_FROM_NAME) TOK_TYPE_LEN,
        } type;
        union {
                LIST_OF_TOKENS(TOKEN_TYPE_CONTENT_FROM_PAIRS)
        } as;
} Token;

#endif // !TOKEN_H_
