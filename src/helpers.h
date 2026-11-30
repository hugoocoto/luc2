#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char *format(const char *fmt, ...);
char *read_entire_file(const char *path);
char *read_entire_file_opened(FILE *f);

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

// For function params
#define __unused __attribute__((__unused__))

// panic() macro - print and exit
#define panic(fmt, ...)                                                                   \
        do {                                                                              \
                fprintf(stderr, "%s:%d: panic: " fmt, __FILE__, __LINE__, ##__VA_ARGS__); \
                abort();                                                                  \
        } while (0)

#define DBG(var, fmt)                                                \
        do {                                                         \
                fprintf(stderr, "[DBG] %s == " fmt "\n", #var, var); \
        } while (0)

#define MIN(a, b) ({               \
        __auto_type _a = (a);      \
        __auto_type _b = (b);      \
        (_a) < (_b) ? (_a) : (_b); \
})

#define MAX(a, b) ({               \
        __auto_type _a = (a);      \
        __auto_type _b = (b);      \
        (_a) > (_b) ? (_a) : (_b); \
})

#define MEMDUP(x) memcpy(malloc(sizeof(x)), &(x), sizeof(x))
#define MEMZERO(x) memset(&(x), 0, sizeof((x)))

#define TRIM_AT(str, c)                             \
        do {                                        \
                char *_x;                           \
                if ((_x = strchr(str, c))) *_x = 0; \
        } while (0)
