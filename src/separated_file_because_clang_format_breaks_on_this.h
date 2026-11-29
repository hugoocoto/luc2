#define TOKEN_REPR_FROM_NAME(name, ...) [TOK_TYPE_##name] = #name,
#define NODE_REPR_FROM_NAME(name, ...) [NODE_TYPE_##name] = #name,
