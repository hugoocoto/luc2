#include "colors.h"
#include <setjmp.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define printf(fmt, ...) fprintf(stdout, COLOR(FG(BLACK)) "[" __FILE__ ":%-3d] " COLOR(RESET) fmt, __LINE__, ##__VA_ARGS__)

#define error(fmt, ...) printf(COLOR(FG(RED), BOLD) "Error: " fmt COLOR(RESET), ##__VA_ARGS__)
#define verror(fmt, ap)                                 \
        do {                                            \
                printf(COLOR(FG(RED), BOLD) "Error: "); \
                vprintf(fmt, ap);                       \
                fprintf(stdout, COLOR(RESET));          \
        } while (0)

#define warning(fmt, ...) printf(COLOR(FG(YELLOW)) "Warning: " fmt COLOR(RESET), ##__VA_ARGS__)

char *format(const char *fmt, ...);
char *read_entire_file(const char *path);
char *read_entire_file_opened(FILE *f);
const char *str_to_cstr(const char *str, int len);

/* helpers for macro recursion */
#define _EMPTY()
#define _DEFER(_id_) _id_ _EMPTY()
#define OBSTRUCT(_id_) _id_ _DEFER(_EMPTY)()

#define EVAL(...) EVAL1(EVAL1(EVAL1(__VA_ARGS__)))
#define EVAL1(...) EVAL2(EVAL2(EVAL2(__VA_ARGS__)))
#define EVAL2(...) EVAL3(EVAL3(EVAL3(__VA_ARGS__)))
#define EVAL3(...) __VA_ARGS__

// join a,b,c,d, ... like a OP b OP c OP ...
// if OP is comma, use __VA_ARGS__ directly
#define JOIN(_op_, ...) __VA_OPT__(EVAL(JOIN_INNER(_op_, __VA_ARGS__)))
#define JOIN_INNER(_op_, a, ...) a __VA_OPT__(_op_ OBSTRUCT(JOIN_INDIRECT)()(_op_, __VA_ARGS__))
#define JOIN_INDIRECT() JOIN_INNER

// For function params
#define __unused __attribute__((__unused__))
#define __nullable

// panic() macro - print and exit
#define panic(fmt, ...)                                                                                                     \
        do {                                                                                                                \
                fprintf(stderr, COLOR(FG(RED), BOLD) "%s:%d: panic: " fmt COLOR(RESET), __FILE__, __LINE__, ##__VA_ARGS__); \
                abort();                                                                                                    \
        } while (0)

#define DBG(var, fmt)                                                                           \
        do {                                                                                    \
                printf(COLOR(FG(YELLOW)) "[DBG] %s == '" fmt "'" COLOR(RESET) "\n", #var, var); \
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


#define DA(type)              \
        struct {              \
                int capacity; \
                int count;    \
                type *items;  \
        }

/* Add E to DA_PTR (pointer to DA). */
#define da_append(da_ptr, ...)                                                                \
        do {                                                                                  \
                if ((da_ptr)->count >= (da_ptr)->capacity) {                                  \
                        (da_ptr)->capacity = (da_ptr)->capacity ? (da_ptr)->capacity * 2 : 4; \
                        (da_ptr)->items    = (__typeof__((da_ptr)->items)) realloc(           \
                        (da_ptr)->items,                                                      \
                        sizeof(*((da_ptr)->items)) * (da_ptr)->capacity);                     \
                }                                                                             \
                (da_ptr)->items[(da_ptr)->count++] = (__VA_ARGS__);                           \
        } while (0)

#define da_extend(da_ptr, ...)                                                \
        do {                                                                  \
                da_foreach(_inner_, __VA_ARGS__) da_append(da_ptr, *_inner_); \
        } while (0)

/* Destroy DA pointed by DA_PTR. */
#define da_destroy(da_ptr)                                       \
        do {                                                     \
                if ((da_ptr) == NULL) break;                     \
                if ((da_ptr)->items && (da_ptr)->capacity > 0) { \
                        free((da_ptr)->items);                   \
                }                                                \
                (da_ptr)->capacity = 0;                          \
                (da_ptr)->count    = 0;                          \
                (da_ptr)->items    = NULL;                       \
        } while (0)

/* Insert element E into DA_PTR at index I. */
#define da_insert(da_ptr, e, i)                                                   \
        do {                                                                      \
                da_append((da_ptr), (__typeof__((e))) { 0 });                     \
                memmove((da_ptr)->items + (i) + 1, (da_ptr)->items + (i),         \
                        ((da_ptr)->count - (i) - 1) * sizeof *((da_ptr)->items)); \
                (da_ptr)->items[(i)] = (e);                                       \
        } while (0)

/* Get the index of a element given a pointer to this element */
#define da_index(da_elem_ptr, da_ptr) ((int) ((da_elem_ptr) - ((da_ptr)->items)))

/* Remove the last element */
#define da_remove_last(da_ptr)                          \
        do {                                            \
                if ((da_ptr)->count) --(da_ptr)->count; \
        } while (0)

/* Remove element at index I. I is evaluated once, before the count changes,
 * so it can depend on the DA (da.count - 1) or have side effects. */
#define da_remove(da_ptr, i)                                                                  \
        do {                                                                                  \
                int _da_remove_i_ = (i);                                                      \
                if (_da_remove_i_ >= 0 && _da_remove_i_ < (da_ptr)->count) {                  \
                        --(da_ptr)->count;                                                    \
                        memmove((da_ptr)->items + _da_remove_i_,                              \
                                (da_ptr)->items + _da_remove_i_ + 1,                          \
                                ((da_ptr)->count - _da_remove_i_) * sizeof *(da_ptr)->items); \
                }                                                                             \
        } while (0)

/* Iterate the DA. I is a pointer to each element (from first to last). */
#define da_foreach(_i_, da)                           \
        for (__auto_type _i_ = (da).items;            \
             (int) ((_i_) - (da).items) < (da).count; \
             ++(_i_))

/* Iterate the DA. I is a pointer to each element (from last to first). */
#define da_foreach_reverse(_i_, da)                     \
        for (__auto_type _i_ = (da).items + (da).count; \
             (_i_) != (da).items && ((void) --(_i_), 1);)

/* Duplicate struct and item buffer (element data copied byte-wise). */
#define da_dup(da_ptr)                                                                                           \
        ({                                                                                                       \
                __auto_type cpy = *(da_ptr);                                                                     \
                cpy.items       = (__typeof__(cpy.items)) malloc((da_ptr)->capacity * sizeof(da_ptr)->items[0]); \
                memcpy(cpy.items, (da_ptr)->items, (da_ptr)->capacity * sizeof(da_ptr)->items[0]);               \
                cpy;                                                                                             \
        })

// Just a little of fun
#define FIRST_UNCHECKED(first, ...) first
#define FIRST(...) __VA_OPT__(FIRST_UNCHECKED(__VA_ARGS__))
#define ARGS_FROM_FIRST_UNCHECKED(first, ...) __VA_OPT__(, __VA_ARGS__)
#define ARGS_FROM_FIRST(...) __VA_OPT__(ARGS_FROM_FIRST_UNCHECKED(__VA_ARGS__))

#if 1
#define BACKTRACE(...)                                                                              \
        do {                                                                                        \
                printf(COLOR(FG(BLACK)) "[BACKTRACE] %s(" FIRST(__VA_ARGS__) ")" COLOR(RESET) "\n", \
                       __func__ ARGS_FROM_FIRST(__VA_ARGS__));                                      \
        } while (0)
#else
#define BACKTRACE(...)
#endif

#define PUBLIC_API
