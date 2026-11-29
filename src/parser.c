#include "parser.h"
#include "lexer.h"

#include <stdlib.h>
#include <string.h>

#define memdup(...) memcpy(malloc(sizeof(__VA_ARGS__)), &(__VA_ARGS__), sizeof(__VA_ARGS__))

Ast *
parse_lit(FILE *in)
{
        return memdup((Ast) {
        .type         = NODE_TYPE_LIT,
        .as.LIT.value = get_token(in),
        });
}

Ast *
parse_sum(FILE *in)
{
        Ast *lhs = parse_lit(in);
        Token t  = get_token(in);
        if (t.type != TOK_TYPE_PLUS) panic("sum is not a sum\n");
        Ast *rhs = parse_lit(in);

        return memdup((Ast) {
        .type       = NODE_TYPE_SUM,
        .as.SUM.lhs = lhs,
        .as.SUM.rhs = rhs,
        });
}

Ast *
parse_program(FILE *in)
{
        return memdup((Ast) {
        .type = NODE_TYPE_PROGRAM,
        .next = parse_sum(in),
        });
}

char *
ast_type_repr(Ast *ast)
{
        static char *ast_lut[] = { LIST_OF_NODES(NODE_REPR_FROM_NAME) };
        if (ast->type > 0 && ast->type < NODE_TYPE_LEN) {
                return ast_lut[ast->type];
        }
        return "ast_type_repr: unknown ast type";
}

void
ast_eval(Ast *ast)
{
        if (ast == NULL) return;
        switch (ast->type) {
        case NODE_TYPE_PROGRAM: ast_eval(ast->next); break;

        case NODE_TYPE_SUM: {
                long lhs    = ast->as.SUM.lhs->as.LIT.value.as.NUMBER.value;
                long rhs    = ast->as.SUM.rhs->as.LIT.value.as.NUMBER.value;
                long result = lhs + rhs;
                printf("= %ld\n", result);
        } break;

        default:
                panic("ast_eval case %s not implemented\n", ast_type_repr(ast));
        }
}

void
ast_free(Ast *ast)
{
        if (ast == NULL) return;
        switch (ast->type) {
        case NODE_TYPE_SUM:
                ast_free(ast->as.SUM.lhs);
                ast_free(ast->as.SUM.rhs);
                break;

        default: break;
        }

        if (ast->next) ast_free(ast->next);
        free(ast);
}

void
parse(FILE *in)
{
        Ast *ast = parse_program(in);
        ast_eval(ast);
        ast_free(ast);
}
