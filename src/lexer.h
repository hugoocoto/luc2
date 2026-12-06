#ifndef LEXER_H_
#define LEXER_H_

#include "helpers.h"

#define LIST_OF_LEXEMES(X)                                  \
        X(SEMICOLON, ";")                                   \
        X(LPARENT, "\\(")                                   \
        X(RPARENT, ")")                                     \
        X(LBRACE, "\\[")                                    \
        X(RBRACE, "]")                                      \
        X(LBRACKET, "\\{|(do)")                             \
        X(RBRACKET, "}|(end)")                              \
        X(AND, "(and)|(\\&\\&)")                            \
        X(CLASS, "class")                                   \
        X(ELSE, "else")                                     \
        X(FALSE, "false")                                   \
        X(FUNCTION, "func")                                 \
        X(VAR, "var")                                       \
        X(FOR, "for")                                       \
        X(IF, "if")                                         \
        X(NIL, "nil")                                       \
        X(OR, "(or)|(\\|\\|)")                              \
        X(AT, "at")                                         \
        X(EXTERN, "extern")                                 \
        X(RETURN, "return")                                 \
        X(TRUE, "true")                                     \
        X(WHILE, "while")                                   \
        X(IDENTIFIER, "[a-zA-Z_][a-zA-Z_0-9]*")             \
        X(STRING, "\"([^\"]|\\\")*\"")                      \
        X(DECIMAL, "([0-9][_0-9]*\\.[_0-9]*)|(\\.[_0-9]*)") \
        X(INTEGER, "[0-9][_0-9]*")                          \
        X(DOT, "\\.")                                       \
        X(COLON_COLON, "::")                                \
        X(COLON, ":")                                       \
        X(HASH, "#")                                        \
        X(COMMA, ",")                                       \
        /*X(MINUS_MINUS, "\\-\\-") */                       \
        X(MINUS, "-")                                       \
        X(PLUS_PLUS, "\\+\\+")                              \
        X(PLUS, "\\+")                                      \
        X(SLASH_SLASH, "//")                                \
        X(SLASH, "/")                                       \
        X(STAR, "\\*")                                      \
        X(BANG_EQUAL, "!=")                                 \
        X(BANG, "!")                                        \
        X(EQUAL_EQUAL, "==")                                \
        X(EQUAL, "=")                                       \
        X(GREATER_EQUAL, ">=")                              \
        X(SHIFT_RIGHT, ">>")                                \
        X(GREATER, ">")                                     \
        X(LESS_EQUAL, "<=")                                 \
        X(SHIFT_LEFT, "<<")                                 \
        X(LESS, "<")                                        \
        X(BITWISE_AND, "\\&")                               \
        X(BITWISE_OR, "\\|")                                \
        X(BITWISE_XOR, "\\^")                               \
        X(BITWISE_NOT, "~")                                 \
        X(END_OF_FILE, "$")

// getters
#define LOL_GET_NAME(name, ...) name
#define LOL_GET_NAME_AS_STR(name, ...) #name
#define LOL_GET_REGEX(name, regex, ...) "^(" regex ")"

// this are x-macro-macros that uses the getters
#define LOL_NAME_TO_SWITCH_CASE_THEN_REPR(...) \
        case LOL_GET_NAME(__VA_ARGS__): return LOL_GET_NAME_AS_STR(__VA_ARGS__);

#define LOL_TO_ENUM_NAME(...) LOL_GET_NAME(__VA_ARGS__),

#define LEXEME(...)         \
        (Lexeme)            \
        {                   \
                __VA_ARGS__ \
        }

typedef struct Lex_Loc Lex_Loc;
typedef struct Lexeme Lexeme;

typedef enum Lex_Type {
        LEX_NOT_ASSIGNED = 0,
        LIST_OF_LEXEMES(LOL_TO_ENUM_NAME)
        LEX_INVALID,
} Lex_Type;

struct Lex_Loc {
        struct {
                int line;
                int offset;
        } number_of;
        struct {
                const char *lexeme;
                const char *file;
                const char *line;
        } ptr_to;
};

struct Lexeme {
        Lex_Loc location;
        int length;
        Lex_Type type;
};

Lex_Loc lexer_start(const char *);

Lexeme lexer_get_and_consume(Lex_Loc *loc);
Lexeme lexer_get(Lex_Loc loc);
void lexer_consume(Lex_Loc *loc);
bool lexer_consume_if_match_type(Lex_Loc *loc, Lex_Type type, Lexeme __nullable *lex);
bool lexer_match_type(Lex_Loc loc, Lex_Type type, Lexeme __nullable *lex);
Lexeme lexer_expect_consume_and_get(Lex_Loc *loc, Lex_Type type, jmp_buf jmpbuf, int jmpval);

void lexer_print_lexeme(Lexeme);
void lexer_report_loc(Lex_Loc loc, int underline_chars);
char *lexer_lexeme_type_repr(Lex_Type t);

#endif // !LEXER_H_
