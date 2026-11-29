#include "lexer.h"
#include "macro_recursion.h"
#include "token.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

Token
parse_number(int c, FILE *in)
{
        long d = 0;

        if (!isdigit(c)) panic("c is not a digit");
        do {
                d *= 10;
                d += c - '0';
        } while (isdigit((c = fgetc(in))));

        ungetc(c, in);

        return (Token) {
                .type            = TOK_TYPE_NUMBER,
                .as.NUMBER.value = d,
        };
}

Token
get_token(FILE *in)
{
        int c = fgetc(in);

repeat:
        switch (c) {
        case '\r':
        case '\t':
        case '\v':
        case ' ': goto repeat; // space

        case '\n':                                         // just REPL stuff - undo in the future
        case EOF: return (Token) { .type = TOK_TYPE_EOF }; // EOF

        case '0' ... '9': return parse_number(c, in); // numbers

        case '+': return (Token) { .type = TOK_TYPE_PLUS };  // +
        case '-': return (Token) { .type = TOK_TYPE_MINUS }; // -
        case '*': return (Token) { .type = TOK_TYPE_STAR };  // *
        case '/': return (Token) { .type = TOK_TYPE_SLASH }; // /

        default:
                fprintf(stderr, "Unknown char ");
                if (isprint(c)) {
                        fprintf(stderr, "%c ", c);
                }
                fprintf(stderr, "(%d)\n", c);
        }

        return (Token) { 0 };
}

char *
token_type_repr(Token t)
{
        static char *tok_lut[] = { LIST_OF_TOKENS(TOKEN_REPR_FROM_NAME) };
        if (t.type > 0 && t.type < TOK_TYPE_LEN) {
                return tok_lut[t.type];
        }
        return "token_type_repr: unknown token";
}
