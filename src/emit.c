#include "emit.h"
#include "expr.h"
#include "lexer.h"
#include "parser.h"
#include "symbol_tables.h"

#include <assert.h>
#include <stdarg.h>

typedef struct Emit_Ctx Emit_Ctx;
typedef struct Emit_Obj Emit_Obj;

struct Emit_Ctx {
        int indent;
        FILE *file;
        int var_count;
};

struct Emit_Obj {
        // type?
        int var_id;
};
#define EMIT_OBJ(...) ((Emit_Obj) { __VA_ARGS__ })

// indent increment/decrement for IR write
#define INDENT_INC 4

#define LON_TO_EMIT_DECLARATION(u, l, ...)              \
        static Emit_Obj emit_##l(__unused Emit_Ctx *ctx \
                                 FUNCTION_PARAMS_START_WITH_COMMA(__VA_ARGS__));
LIST_OF_NODES(LON_TO_EMIT_DECLARATION)

#define LON_TO_CASE_THEN_EMIT(u, l, ...)                                                 \
        case LON_GET_NAME(u, l, __VA_ARGS__):                                            \
                emit_##l(&ctx LON_TO_FUNCTION_ARGS_START_WITH_COMMA(u, l, __VA_ARGS__)); \
                break;

static int
emitln(Emit_Ctx *ctx, const char *fmt, ...)
{
        int n = 0;
        va_list ap;
        va_start(ap, fmt);
        n += fprintf(ctx->file, "%*s", ctx->indent, "");
        n += vfprintf(ctx->file, fmt, ap);
        n += fprintf(ctx->file, "\n");
        va_end(ap);
        return n;
}

static __unused int
indent(Emit_Ctx *ctx)
{
        assert(ctx->indent >= 0); // only reachable in bad initialization
        ctx->indent += INDENT_INC;
        return ctx->indent;
}

static __unused int
outdent(Emit_Ctx *ctx)
{
        assert(ctx->indent >= 0); // only reachable in bad initialization
        if (ctx->indent == 0) panic("Can not outdent: indent is zero\n");
        if (ctx->indent - INDENT_INC < 0) panic("Can not outdent: indent decrement is too big\n");
        ctx->indent -= INDENT_INC;
        return ctx->indent;
}

void
emit(Node *node)
{
        Emit_Ctx ctx = {
                .indent = 0,
                .file   = stdout,
        };
        switch (node->type) {
                LIST_OF_NODES(LON_TO_CASE_THEN_EMIT)
        default: panic("emit: case %s not implemented\n",
                       parser_node_type_repr(node->type));
        }
}

static Emit_Obj
emit_program(Emit_Ctx __unused *ctx, __attribute__((__unused__)) Node_List stmts)
{
        // we define main to test, then user is going to define it
        emitln(ctx, "export function w $main() {");
        indent(ctx);
        emitln(ctx, "ret 0");
        outdent(ctx);
        emitln(ctx, "}");
        emitln(ctx, "");
        da_foreach(node, stmts)
        {
                emit(*node);
        }
        return EMIT_OBJ(0);
}

static Emit_Obj
emit_declaration(Emit_Ctx __unused *ctx)
{
        panic("%s body not implemented\n", __FUNCTION__);
}

static Emit_Obj
emit_vardecl(Emit_Ctx __unused *ctx, __attribute__((__unused__)) const char *name, __attribute__((__unused__)) const char *type, __attribute__((__unused__)) Expr *value)
{
        panic("%s body not implemented\n", __FUNCTION__);
}

static Emit_Obj
emit_funcdecl(Emit_Ctx __unused *ctx)
{
        panic("%s body not implemented\n", __FUNCTION__);
}

static Emit_Obj
emit_stmt(Emit_Ctx __unused *ctx)
{
        panic("%s body not implemented\n", __FUNCTION__);
}

static Emit_Obj
emit_if(Emit_Ctx __unused *ctx)
{
        panic("%s body not implemented\n", __FUNCTION__);
}

static Emit_Obj
emit_return(Emit_Ctx __unused *ctx)
{
        panic("%s body not implemented\n", __FUNCTION__);
}

static Emit_Obj
emit_assert(Emit_Ctx __unused *ctx)
{
        panic("%s body not implemented\n", __FUNCTION__);
}

static Emit_Obj
emit_literal(Emit_Ctx __unused *ctx, __attribute__((__unused__)) Lexeme value)
{
        switch (value.type) {
        case INTEGER: {
                int var0 = ctx->var_count++;
                long n   = lex_parse_long(value);
                emitln(ctx, "l %%expr%d = %d", var0, n);
                return EMIT_OBJ(.var_id = var0);
        }

        default:
                panic("%s: branch %s not implemented\n", __FUNCTION__, lexer_lexeme_type_repr(value.type));
        }
        return (Emit_Obj) {
                .var_id = ctx->var_count,
        };
}

static Emit_Obj
emit_exprstmt(Emit_Ctx __unused *ctx, __attribute__((__unused__)) Expr *value)
{
        assert(value);
        switch (value->type) {
        case GROUP:
                // this is not recursion
                return emit_exprstmt(ctx, value->as.group.inner);
        case LITERAL:
                return emit_literal(ctx, value->as.literal.value);
        case ASSIGNMENT:
        case ANDEXPR:
        case OREXPR:
        case EQUALITY:
        case COMPARISON:
        case TERM:
        case FACTOR:
        case UNARY:
        case CALL:
        default: panic("%s with expr type %s not implemented\n", __FUNCTION__, expr_type_repr(value->type));
        }
        panic("%s: unreachable\n", __FUNCTION__);
}

static Emit_Obj
emit_block(Emit_Ctx __unused *ctx)
{
        panic("%s body not implemented\n", __FUNCTION__);
}
