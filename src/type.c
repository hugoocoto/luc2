#include "type.h"

#define TRUE_IF(ret, ...)              \
        if ((__VA_ARGS__)) {           \
                if (comp) *comp = ret; \
                return true;           \
        }

#define FALSE_IF(...)         \
        if ((__VA_ARGS__)) {  \
                return false; \
        }

bool
type_is_compatible_for_binop(Lex_Type op, Type lhs, Type rhs, __unused Type *comp)
{
        switch (op) {
        case PLUS:
                TRUE_IF(lhs, lhs == rhs);
                break;
        default:
                break;
        }
        panic("operation %s is not inplemented for %s and %s\n",
              lexer_lexeme_type_repr(op),
              type_type_repr(lhs),
              type_type_repr(rhs));
}

char *
type_type_repr(Type t)
{
        switch (t) {
                LIST_OF_TYPES(LOT_NAME_TO_SWITCH_CASE_THEN_REPR)
        case TYPE_UNDEFINED:
                panic("Trying to repr undefined type\n");
        default:
                panic("Type %d not implemented\n", t);
        }
}

char *
type_get_qbe_repr(Type t)
{
        switch (t) {
                LIST_OF_TYPES(LOT_QBE_NAME_TO_SWITCH_CASE_THEN_REPR)
        default:
                panic("Type %d not implemented\n", t);
        }
}
