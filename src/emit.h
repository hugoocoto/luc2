#ifndef EMIT_H_
#define EMIT_H_

#include "helpers.h"
#include "parser.h"

typedef struct Emit_Ctx Emit_Ctx;
typedef struct Emit_Obj Emit_Obj;
typedef struct Type Type;

struct Emit_Ctx {
        int indent;
        FILE *file;
};

struct Type {
        // todo
        enum { TYPE_UNKNOWN } type;
};

struct Emit_Obj {
        // I hope god free this memory
        char *var_name;
        Type type;
};

#define EMIT_OBJ(...) ((Emit_Obj) { __VA_ARGS__ })

void emit(Emit_Ctx *ctx, Node *root);

#endif // !EMIT_H_
