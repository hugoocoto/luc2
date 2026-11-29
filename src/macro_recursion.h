/* helpers for macro recursion */
#define _EMPTY()
#define _DEFER(_id_) _id_ _EMPTY()
#define OBSTRUCT(_id_) _id_ _DEFER(_EMPTY)()

#define EVAL(...) EVAL1(EVAL1(EVAL1(__VA_ARGS__)))
#define EVAL1(...) EVAL2(EVAL2(EVAL2(__VA_ARGS__)))
#define EVAL2(...) EVAL3(EVAL3(EVAL3(__VA_ARGS__)))
#define EVAL3(...) EVAL4(EVAL4(EVAL4(__VA_ARGS__)))
#define EVAL4(...) EVAL5(EVAL5(EVAL5(__VA_ARGS__)))
#define EVAL5(...) __VA_ARGS__

// join a,b,c,d, ... like a OP b OP c OP ...
// if OP is comma, use __VA_ARGS__ directly
#define JOIN(_op_, ...) __VA_OPT__(EVAL(JOIN_INNER(_op_, __VA_ARGS__)))
#define JOIN_INNER(_op_, a, ...) a __VA_OPT__(_op_ OBSTRUCT(JOIN_INDIRECT)()(_op_, __VA_ARGS__))
#define JOIN_INDIRECT() JOIN_INNER

// Supress unused warning
#define Unused(x, ...) EVAL(UNUSED_INNER(x, ##__VA_ARGS__))
#define UNUSED_INNER(x, ...) \
        (void) x;            \
        __VA_OPT__(OBSTRUCT(UNUSED_INDIRECT)()(__VA_ARGS__))
#define UNUSED_INDIRECT() UNUSED_INNER

// panic() macro - print and exit
#define panic(fmt, ...)                                                                   \
        do {                                                                              \
                fprintf(stderr, "%s:%d: panic: " fmt, __FILE__, __LINE__, ##__VA_ARGS__); \
                abort();                                                                  \
        } while (0)
