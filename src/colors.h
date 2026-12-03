/* The GOAT of the ANSI-term Colors - An ergonomic approach By Hugo Coto.
 *
 * The 'COLOR()' macro accepts modifiers and returns a compile time literal
 * constant string. You can add as many modifiers as you want (22 max due to
 * implementation but they are more than enough).
 *
 * Examples:
 *   COLOR(FG(RED), BG(BLUE)) -> red foreground on blue background
 *                               use it inside a printf for example
 *
 *   printf(COLOR(BOLD, %d) "Hello, World!\n", FG(RED)) -> This looks weird but
 *                                                         it also works
 *
 *   As of 2026, you can use true-color (RGB)!
 *   Just write COLOR(BG(RGB(255, 0, 255)))
 *
 *   256-color palette: COLOR(FG(EIGHTBIT(208))) -> orange foreground
 *
 *   Bright variants: COLOR(FG(BRIGHT(CYAN))) or COLOR(BRIGHT(FG(CYAN)))
 *
 *   Always reset when you are done, or the style leaks into later output:
 *     puts(COLOR(BOLD, UNDERLINE) "title" COLOR(RESET));
 *
 *   Name your styles once and reuse them, they are just string literals:
 *     #define STYLE_ERROR COLOR(BOLD, FG(RED))
 *     fprintf(stderr, STYLE_ERROR "error:" COLOR(RESET) " %s\n", msg);
 *
 *   Turn one attribute off and keep the rest:
 *     puts(COLOR(BOLD, FG(GREEN)) "ok" COLOR(BOLD_OFF) " done" COLOR(RESET));
 *
 * Note: You can't store the colors in variables and use it directly. Use
 * printf(COLOR(%d, %d) "Hello, World!\n", fg_color, bg_color);
 * if you need that. Make sure the colors are well defined. Sorry for that,
 * macros are great at comptime but they have nothing to do at runtime.
 *
 * SPDX-License-Identifier: zlib
 */

#define COLOR(...) __VA_OPT__("\033[" EVAL(COLOR_INNER(__VA_ARGS__)) "m")

#define FG(x) FG_##x
#define BG(x) BG_##x

#define BRIGHT(x) BRIGHT_##x
#define FG_BRIGHT(x) BRIGHT_FG_##x
#define BG_BRIGHT(x) BRIGHT_BG_##x
#define BRIGHT_FG(x) BRIGHT_FG_##x
#define BRIGHT_BG(x) BRIGHT_BG_##x

#define RGB(r, g, b) 2, r, g, b
#define BG_RGB(r, g, b) SET_BACKGROUND, RGB(r, g, b)
#define FG_RGB(r, g, b) SET_FOREGROUND, RGB(r, g, b)

#define EIGHTBIT(n) 5, n
#define BG_EIGHTBIT(n) SET_BACKGROUND, EIGHTBIT(n)
#define FG_EIGHTBIT(n) SET_FOREGROUND, EIGHTBIT(n)

#define BLACK 0
#define RED 1
#define GREEN 2
#define YELLOW 3
#define BLUE 4
#define PURPLE 5
#define CYAN 6
#define WHITE 7

// same as FG(C)
#define FG_BLACK 30
#define FG_RED 31
#define FG_GREEN 32
#define FG_YELLOW 33
#define FG_BLUE 34
#define FG_PURPLE 35
#define FG_CYAN 36
#define FG_WHITE 37

// same as BG(C)
#define BG_BLACK 40
#define BG_RED 41
#define BG_GREEN 42
#define BG_YELLOW 43
#define BG_BLUE 44
#define BG_PURPLE 45
#define BG_CYAN 46
#define BG_WHITE 47

// same as BRIGHT(FG(C)) or FG(BRIGHT(C))
#define BRIGHT_FG_BLACK 90
#define BRIGHT_FG_RED 91
#define BRIGHT_FG_GREEN 92
#define BRIGHT_FG_YELLOW 93
#define BRIGHT_FG_BLUE 94
#define BRIGHT_FG_PURPLE 95
#define BRIGHT_FG_CYAN 96
#define BRIGHT_FG_WHITE 97

// same as BRIGHT(BG(C)) or BG(BRIGHT(C))
#define BRIGHT_BG_BLACK 100
#define BRIGHT_BG_RED 101
#define BRIGHT_BG_GREEN 102
#define BRIGHT_BG_YELLOW 103
#define BRIGHT_BG_BLUE 104
#define BRIGHT_BG_PURPLE 105
#define BRIGHT_BG_CYAN 106
#define BRIGHT_BG_WHITE 107

#define RESET 0

#define BOLD 1
#define FAINT 2
#define ITALIC 3
#define UNDERLINE 4
#define SLOW_BLINK 5
#define RAPID_BLINK 6
#define REVERSE_VIDEO 7
#define CONCEAL 8
#define CROSSED_OUT 9
#define DOUBLY_UNDERLINED 21
#define NORMAL_INTENSITY 22 // turns off both bold and faint
#define BOLD_OFF NORMAL_INTENSITY
#define NOT_ITALIC 23
#define UNDERLINE_OFF 24
#define BLINK_OFF 25
#define INVERSE_OFF 27
#define REVEAL_CONCEAL_OFF 28
#define NOT_CROSSED_OUT 29
#define SET_FOREGROUND 38
#define FOREGROUND 39
#define SET_BACKGROUND 48
#define BACKGROUND 49
#define FRAMED 51
#define ENCIRCLED 52
#define OVERLINED 53
#define NOT_FRAMED 54
#define NOT_OVERLINED 55

/* helpers for macro recursion */
#define _EMPTY()
#define _DEFER(_id_) _id_ _EMPTY()
#define OBSTRUCT(_id_) _id_ _DEFER(_EMPTY)()

#define EVAL(...) EVAL1(EVAL1(EVAL1(__VA_ARGS__)))
#define EVAL1(...) EVAL2(EVAL2(EVAL2(__VA_ARGS__)))
#define EVAL2(...) EVAL3(EVAL3(EVAL3(__VA_ARGS__)))
#define EVAL3(...) __VA_ARGS__

#define COLOR_INNER(a, ...) #a __VA_OPT__(";" OBSTRUCT(COLOR_INDIRECT)()(__VA_ARGS__))
#define COLOR_INDIRECT() COLOR_INNER

/* Copyright (C) 2026 Hugo Coto
 *
 *  This software is provided 'as-is', without any express or implied
 *  warranty.  In no event will the authors be held liable for any damages
 *  arising from the use of this software.
 *
 *  Permission is granted to anyone to use this software for any purpose,
 *  including commercial applications, and to alter it and redistribute it
 *  freely, subject to the following restrictions:
 *
 *  1. The origin of this software must not be misrepresented; you must not
 *     claim that you wrote the original software. If you use this software
 *     in a product, an acknowledgment in the product documentation would be
 *     appreciated but is not required.
 *  2. Altered source versions must be plainly marked as such, and must not be
 *     misrepresented as being the original software.
 *  3. This notice may not be removed or altered from any source distribution.
 */
