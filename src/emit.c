#include "emit.h"
#include "expr.h"
#include "lexer.h"
#include "parser.h"
#include "symbol_tables.h"
#include "type.h"

#include <assert.h>
#include <stdarg.h>

// indent increment/decrement for IR write
#define INDENT_INC 4

#define LON_TO_EMIT_DECLARATION(u, l, ...)              \
        static Emit_Obj emit_##l(__unused Emit_Ctx *ctx \
                                 FUNCTION_PARAMS_START_WITH_COMMA(__VA_ARGS__));
LIST_OF_NODES(LON_TO_EMIT_DECLARATION)

#define LON_TO_CASE_THEN_EMIT(u, l, ...)                                                \
        case LON_GET_NAME(u, l, __VA_ARGS__):                                           \
                emit_##l(ctx LON_TO_FUNCTION_ARGS_START_WITH_COMMA(u, l, __VA_ARGS__)); \
                break;

__unused static char *
get_var_name()
{
        static int counter = 0;
        return format("var%d", counter++);
}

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
emit(Emit_Ctx *ctx, Node *node)
{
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
        emitln(ctx, "@start");
        indent(ctx);
        da_foreach(node, stmts)
        {
                emit(ctx, *node);
        }
        emitln(ctx, "ret 0");
        outdent(ctx);
        emitln(ctx, "}");
        emitln(ctx, "");
        return EMIT_OBJ("function main", 0);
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
                long n = lex_parse_long(value);
                return EMIT_OBJ(.var_name = format("%ld", n), .type = TYPE_INTEGER);
        }

        case DECIMAL: {
                double n = lex_parse_double(value);
                return EMIT_OBJ(.var_name = format("d_%lf", n), .type = TYPE_DECIMAL);
        }

        default:
                panic("%s: branch %s not implemented\n", __FUNCTION__, lexer_lexeme_type_repr(value.type));
        }
        panic("Unreachable\n");
}

static Emit_Obj
emit_binop(Emit_Ctx __unused *ctx, Lex_Type op, Expr *l, Expr *r)
{
        Emit_Obj lhs  = emit_exprstmt(ctx, l);
        Emit_Obj rhs  = emit_exprstmt(ctx, r);
        char *varname = get_var_name();
        Type compatible_type;
        if (!type_is_compatible_for_binop(PLUS, lhs.type, rhs.type, &compatible_type)) {
                panic("Operation %s is not inplemented for %s and %s\n",
                      lexer_lexeme_type_repr(op),
                      type_type_repr(lhs.type),
                      type_type_repr(rhs.type));
        }
        char *trepr = type_get_qbe_repr(compatible_type);
        if (compatible_type != lhs.type) panic("Cast not implemented");
        if (compatible_type != rhs.type) panic("Cast not implemented");
        emitln(ctx, "%%%s =%s add %s, %s", varname, trepr, lhs.var_name, rhs.var_name);
        return EMIT_OBJ(.var_name = format("%%%s", varname), .type = compatible_type);
}

static Emit_Obj
emit_exprstmt(Emit_Ctx __unused *ctx, __attribute__((__unused__)) Expr *value)
{
        assert(value);
        switch (value->type) {
        case GROUP: // this is not recursion
                return emit_exprstmt(ctx, value->as.group.inner);

        case LITERAL:
                return emit_literal(ctx, value->as.literal.value);

        case TERM:
                switch (value->as.term.op.type) {
                case PLUS:
                case MINUS:
                        return emit_binop(ctx, value->as.term.op.type,
                                          value->as.term.lhs,
                                          value->as.term.rhs);

                default: panic("unsupported term operator %.*s (%s)\n",
                               value->as.term.op.length,
                               value->as.term.op.location.ptr_to.lexeme,
                               lexer_lexeme_type_repr(value->as.term.op.type));
                }

        case ASSIGNMENT:
        case ANDEXPR:
        case OREXPR:
        case EQUALITY:
        case COMPARISON:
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
