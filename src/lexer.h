#ifndef LEXER_H_
#define LEXER_H_

#include "helpers.h"

#define LIST_OF_LEXEMES(X)                                       \
        X(SEMICOLON, SEMICOLON, ";")                             \
        X(LPARENT, LPARENT, "\\(")                               \
        X(RPARENT, RPARENT, ")")                                 \
        X(LBRACE, LBRACE, "\\[")                                 \
        X(RBRACE, RBRACE, "]")                                   \
        X(LBRACKET, LBRACKET, "\\{|(do)")                        \
        X(RBRACKET, RBRACKET, "}|(end)")                         \
        X(AND, AND, "(and)|(\\&\\&)")                            \
        X(CLASS, CLASS, "class")                                 \
        X(ELSE, ELSE, "else")                                    \
        X(FALSE, FALSE, "false")                                 \
        X(FUNCTION, FUNC, "func")                                \
        X(VAR, VAR, "var")                                       \
        X(FOR, FOR, "for")                                       \
        X(IF, IF, "if")                                          \
        X(NIL, NIL, "nil")                                       \
        X(OR, OR, "(or)|(\\|\\|)")                               \
        X(AT, AT, "at")                                          \
        X(EXTERN, EXTERN, "extern")                              \
        X(RETURN, RETURN, "return")                              \
        X(TRUE, TRUE, "true")                                    \
        X(WHILE, WHILE, "while")                                 \
        X(ASSERT, ASSERT, "assert")                              \
        X(IDENTIFIER, ID, "[a-zA-Z_][a-zA-Z_0-9]*")              \
        X(STRING, STR, "\"(([^\"]+)|([\\][\"]))*\"")             \
        X(DECIMAL, DEC, "([0-9][_0-9]*\\.[_0-9]*)|(\\.[_0-9]*)") \
        X(INTEGER, INT, "[0-9][_0-9]*")                          \
        X(DOT, DOT, "\\.")                                       \
        X(COLON_COLON, COLON_COLON, "::")                        \
        X(COLON, COLON, ":")                                     \
        X(HASH, HASH, "#")                                       \
        X(COMMA, COMMA, ",")                                     \
        /*X(MINUS_MINUS,MINUS_MINUS, "\\-\\-") */                \
        X(MINUS, MINUS, "-")                                     \
        X(PLUS_PLUS, PLUS_PLUS, "\\+\\+")                        \
        X(PLUS, PLUS, "\\+")                                     \
        X(SLASH_SLASH, SLASH_SLASH, "//")                        \
        X(SLASH, SLASH, "/")                                     \
        X(STAR, STAR, "\\*")                                     \
        X(BANG_EQUAL, BANG_EQUAL, "!=")                          \
        X(BANG, BANG, "!")                                       \
        X(EQUAL_EQUAL, EQUAL_EQUAL, "==")                        \
        X(EQUAL, EQUAL, "=")                                     \
        X(GREATER_EQUAL, GREATER_EQUAL, ">=")                    \
        X(SHIFT_RIGHT, SHIFT_RIGHT, ">>")                        \
        X(GREATER, GREATER, ">")                                 \
        X(LESS_EQUAL, LESS_EQUAL, "<=")                          \
        X(SHIFT_LEFT, SHIFT_LEFT, "<<")                          \
        X(LESS, LESS, "<")                                       \
        X(BITWISE_AND, BITWISE_AND, "\\&")                       \
        X(BITWISE_OR, BITWISE_OR, "\\|")                         \
        X(BITWISE_XOR, BITWISE_XOR, "\\^")                       \
        X(BITWISE_NOT, BITWISE_NOT, "~")                         \
        X(END_OF_FILE, END_OF_FILE, "$")

// getters
#define LOL_GET_NAME(name, ...) name
#define LOL_GET_NAME_AS_STR(name, short, ...) #name
#define LOL_GET_SHORT_AS_STR(name, short, ...) #short
#define LOL_GET_REGEX(name, short, regex, ...) "^(" regex ")"

// this are x-macro-macros that uses the getters
#define LOL_NAME_TO_SWITCH_CASE_THEN_REPR(...) \
        case LOL_GET_NAME(__VA_ARGS__): return LOL_GET_SHORT_AS_STR(__VA_ARGS__);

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
