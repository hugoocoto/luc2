#ifndef LEXER_H_
#define LEXER_H_ 1

#include "token.h"
#include <stdio.h>

Token get_token(FILE *in);
char *token_type_repr(Token);

#endif // !LEXER_H_
