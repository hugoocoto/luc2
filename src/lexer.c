#include "lexer.h"
#include "helpers.h"

#include <assert.h>
#include <ctype.h>
#include <regex.h>
#include <stdio.h>

static void
jmp_over_spaces(Lex_Loc *loc)
{
        while (true) {
                char current_char = *loc->ptr_to.lexeme;
                assert(current_char == loc->ptr_to.line[loc->number_of.offset]);

                if (current_char == EOF) break;

                if (current_char == '#') {
                        for (;;) {
                                char c = loc->ptr_to.line[loc->number_of.offset];
                                if (c == '\n' || c == 0 || c == EOF) {
                                        break;
                                }
                                loc->ptr_to.lexeme += 1;
                                loc->number_of.offset += 1;
                        }
                        continue;
                }


                if (current_char == '\n') {
                        // avance by 1 char and jump to the new line
                        loc->ptr_to.line += loc->number_of.offset + 1;
                        loc->ptr_to.lexeme = loc->ptr_to.line;
                        loc->number_of.line += 1;
                        loc->number_of.offset = 0;
                        continue;
                }

                if (isspace(current_char)) {
                        // avance by 1 char
                        loc->ptr_to.lexeme += 1;
                        loc->number_of.offset += 1;
                        continue;
                }

                break;
        }
}

static Lex_Loc
lex_avance(Lex_Loc loc, int len)
{
        jmp_over_spaces(&loc);

        /* avance by len char. May overflow */
        for (int i = 0; i < len; i++) {
                loc.ptr_to.lexeme += 1;
                loc.number_of.offset += 1;
        }

        jmp_over_spaces(&loc);

        return loc;
}

static bool
loc_is_valid(Lex_Loc loc)
{
        if (loc.ptr_to.lexeme == NULL ||
            loc.ptr_to.file == NULL ||
            loc.ptr_to.line == NULL) {
                DBG(loc.ptr_to.lexeme, "%p");
                DBG(loc.ptr_to.line, "%p");
                DBG(loc.ptr_to.file, "%p");
                return false;
        }
        return true;
}

#define LOL_DEFINE_REGEX_WRAPPERS(name, ...)                               \
        static inline regex_t *name##_get_regex()                          \
        {                                                                  \
                static bool init = false;                                  \
                static regex_t reg;                                        \
                if (init) return &reg;                                     \
                int flags = REG_EXTENDED | /* Use POSIX Extended RE */     \
                            REG_ICASE;     /* Do not differentiate case */ \
                int errcode;                                               \
                char *regex = LOL_GET_REGEX(name, __VA_ARGS__);            \
                if ((errcode = regcomp(&reg, regex, flags))) {             \
                        char errbuf[1024];                                 \
                        regerror(errcode, &reg, errbuf, sizeof errbuf);    \
                        panic("regex: %s\n\t\t-> in %s: `%s`\n\n",         \
                              errbuf, #name, regex);                       \
                        exit(1);                                           \
                }                                                          \
                init = true;                                               \
                return &reg;                                               \
        }

LIST_OF_LEXEMES(LOL_DEFINE_REGEX_WRAPPERS)

#define LOL_REGEX_MATCH_OR_ELSE(name, ...)                                      \
        if (regex_match(loc.ptr_to.lexeme, name##_get_regex(), &len)) {         \
                /*printf("Match: %.*s (len %d) @%p (Type: %s)\n",               \
                                     len, loc.ptr_to.lexeme,                    \
                                     len, loc.ptr_to.lexeme,                    \
                                     lexer_lexeme_type_repr(name)); */          \
                return LEXEME(.length   = len,                                  \
                              .location = loc,                                  \
                              .type     = LOL_TO_ENUM_NAME(name, __VA_ARGS__)); \
        }

static bool
regex_match(const char *text, regex_t *regex, int *match_len)
{
        regmatch_t pmatch;
        if (regexec(regex, text, 1, &pmatch, 0)) return false;
        // DBG(pmatch.rm_so, "%d");
        // DBG(text, "%s");
        assert(pmatch.rm_so == 0);
        *match_len = pmatch.rm_eo;
        return true;
}

PUBLIC_API void
lexer_report_loc(Lex_Loc loc, int underline_chars)
{
        if (!loc_is_valid(loc)) {
                panic("Invalid location: locators are null\n");
        }

        // this function is not properly tested
        char *prefix;
        int prefix_len = asprintf(&prefix, "%d: %d", loc.number_of.line + 1,
                                  loc.number_of.offset + 1);

        // if offset + underline_chars > sizeof line
        // it's going to do weird things
        char line[80] = { 0 };
        snprintf(line, sizeof line - 1, "%s", *loc.ptr_to.line ? loc.ptr_to.line : " [end of file]");
        TRIM_AT(line, '\n');

        int i;
        printf("%s | %.*s\n", prefix, (int) sizeof line, line);
        printf("%*s | ", prefix_len, "");
        for (i = 0; i < loc.number_of.offset && i < (int) sizeof line; i++) {
                putchar(' ');
        }
        for (i = 0; i < underline_chars && i < (int) sizeof line; i++) {
                putchar('^');
        }
        puts("");
}

PUBLIC_API void
lexer_consume(Lex_Loc *loc)
{
        Lexeme l = lexer_get(*loc);
        *loc     = lex_avance(*loc, l.length);
        assert(*l.location.ptr_to.lexeme != 0);
}

PUBLIC_API Lexeme
lexer_get(Lex_Loc loc)
{
        if (!loc_is_valid(loc)) {
                panic("Invalid location: locators are null\n");
        }

        jmp_over_spaces(&loc);

        char current_char = loc.ptr_to.line[loc.number_of.offset];


        if (isspace(current_char)) panic("spaces must be already jumped\n");

        int len = 0;
        LIST_OF_LEXEMES(LOL_REGEX_MATCH_OR_ELSE)

        // This case is already covered by the regex if END_OF_FILE regex is "$"
        if (current_char == '\0' || current_char == EOF) {
                panic("This should be already matched\n");
                return LEXEME(.location = loc,
                              .type     = END_OF_FILE,
                              .length   = 0);
        }

        lexer_report_loc(loc, 1);
        panic("Lexeme '%c' does not match any regex at line %d, offset %d\n",
              current_char, loc.number_of.line + 1, loc.number_of.offset + 1);
}

PUBLIC_API Lexeme
lexer_get_and_consume(Lex_Loc *loc)
{
        Lexeme lex = lexer_get(*loc);
        *loc       = lex_avance(*loc, lex.length);
        return lex;
}

PUBLIC_API bool
lexer_match_type(Lex_Loc loc, Lex_Type type, Lexeme __nullable *lex)
{
        Lexeme l = lexer_get(loc);
        if (lex) *lex = l;
        return l.type == type;
}

PUBLIC_API bool
lexer_consume_if_match_type(Lex_Loc *loc, Lex_Type type, Lexeme __nullable *lex)
{
        Lexeme l;
        if (lexer_match_type(*loc, type, &l)) {
                if (lex) *lex = l;
                *loc = lex_avance(*loc, l.length);
                return true;
        }
        return false;
}

PUBLIC_API Lex_Loc
lexer_start(const char *file_content)
{
        Lex_Loc loc = {
                .number_of.line   = 0,
                .number_of.offset = 0,
                .ptr_to.file      = file_content,
                .ptr_to.line      = file_content,
                .ptr_to.lexeme    = file_content,
        };
        assert(loc_is_valid(loc));
        return loc;
}

PUBLIC_API void
lexer_print_lexeme(Lexeme lex)
{
        printf("[%3d:%-3d] %s: '%.*s' (lenght %d)\n",
               lex.location.number_of.line + 1,
               lex.location.number_of.offset + 1,
               lexer_lexeme_type_repr(lex.type),
               lex.length, lex.location.ptr_to.lexeme,
               lex.length);
}

PUBLIC_API char *
lexer_lexeme_type_repr(Lex_Type t)
{
        // I don't use a lookup table because clang formatting breaks when I
        // define the X macro for each element of the table (the [XXX] = "YYY",)
        switch (t) {
                LIST_OF_LEXEMES(LOL_NAME_TO_SWITCH_CASE_THEN_REPR)
        default:
                panic("Unknown token type %d\n", t);
        }
}

double
lex_parse_double(Lexeme lex)
{
        // pray to not get overflowed
        double n = 0;
        int i    = 0;
        double p = 1;
        for (; i < lex.length; i++) {
                if (lex.location.ptr_to.lexeme[i] == '_') continue;
                if (lex.location.ptr_to.lexeme[i] == '.') {
                        i++; // consume dot
                        break;
                }

                if (!isdigit(lex.location.ptr_to.lexeme[i])) panic("Lex '%.*s' is not a digit\n", lex.length,
                                                                   lex.location.ptr_to.lexeme);
                n *= 10;
                n += lex.location.ptr_to.lexeme[i] - '0';
        }

        for (; i < lex.length; i++) {
                if (lex.location.ptr_to.lexeme[i] == '_') continue;
                if (!isdigit(lex.location.ptr_to.lexeme[i])) panic("Lex '%.*s' is not a digit\n", lex.length,
                                                                   lex.location.ptr_to.lexeme);
                p /= 10;
                n += (lex.location.ptr_to.lexeme[i] - '0') * p;
        }
        return n;
}

long
lex_parse_long(Lexeme lex)
{
        // pray to not get overflowed
        long n      = 0;
        bool is_neg = false;
        for (int i = 0; i < lex.length; i++) {
                if (lex.location.ptr_to.lexeme[i] == '+') continue;
                if (lex.location.ptr_to.lexeme[i] == '_') continue;
                if (lex.location.ptr_to.lexeme[i] == '-') {
                        is_neg = !is_neg;
                        continue;
                }
                if (!isdigit(lex.location.ptr_to.lexeme[i])) panic("Lex '%.*s' is not a digit\n", lex.length,
                                                                   lex.location.ptr_to.lexeme);
                n *= 10;
                n += lex.location.ptr_to.lexeme[i] - '0';
        }
        return is_neg ? -n : n;
}
