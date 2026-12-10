#ifndef TYPE_H_
#define TYPE_H_

#include "parser.h"

#define LIST_OF_TYPES(X)     \
        X(INTEGER, int, "l") \
        X(DECIMAL, float, "d")

#define LOT_TO_ENUM_NAME(name, ...) TYPE_##name
#define LOT_TO_ENUM_ENTRY(...) LOT_TO_ENUM_NAME(__VA_ARGS__),

#define LOT_NAME_TO_SWITCH_CASE_THEN_REPR(name, ...) \
        case LOT_TO_ENUM_NAME(name): return #name;

#define LOT_QBE_NAME_TO_SWITCH_CASE_THEN_REPR(name, kword, qbe, ...) \
        case LOT_TO_ENUM_NAME(name): return qbe;

typedef enum Type_Type {
        TYPE_UNDEFINED = 0,
        LIST_OF_TYPES(LOT_TO_ENUM_ENTRY)
} Type;

bool type_is_compatible_for_binop(Lex_Type op, Type lhs, Type rhs, Type *comp);
char *type_type_repr(Type t);
char *type_get_qbe_repr(Type t);

#endif // !TYPE_H_
