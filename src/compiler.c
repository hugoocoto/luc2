#include "compiler.h"

#include <assert.h>
#include <ctype.h>
#include <regex.h>

bool
compiler_is_loc_valid(Lex_Loc loc)
{
        // todo: test if this works - this case should never be reached
        if (loc.ptr_to.lexeme == NULL || loc.ptr_to.file == NULL || loc.ptr_to.line == NULL) {
                DBG(loc.ptr_to.lexeme, "%p");
                DBG(loc.ptr_to.line, "%p");
                DBG(loc.ptr_to.file, "%p");
                return false;
        }
        return true;
}

Lex_Loc
compiler_start_lexer(const char *file_content)
{
        Lex_Loc loc = {
                .number_of.line   = 0,
                .number_of.offset = 0,
                .ptr_to.file      = file_content,
                .ptr_to.line      = file_content,
                .ptr_to.lexeme    = file_content,
        };
        return loc;
}

char *
compiler_lex_type_repr(Lex_Type t)
{
        switch (t) {
                LIST_OF_LEXEMES(LOL_NAME_TO_SWITCH_CASE_THEN_REPR)
        default:
                panic("Unknown token type %d\n", t);
        }
}

void
compiler_print_lexeme(Lexeme lex)
{
        printf("Lex type: '%s' literal: '%.*s' at: line %d, offset %d\n", compiler_lex_type_repr(lex.type), lex.length, lex.location.ptr_to.lexeme, lex.location.number_of.line, lex.location.number_of.offset);
}

void
compiler_report_loc(Lex_Loc loc, int underline_chars)
{
        if (!compiler_is_loc_valid(loc)) panic("Invalid location: locators are null\n");

        // this function is not properly tested
        char *prefix;
        int prefix_len = asprintf(&prefix, "%d: %d", loc.number_of.line + 1, loc.number_of.offset + 1);

        // if offset + underline_chars > sizeof line it's going to do weird things
        char line[80] = { 0 };
        snprintf(line, sizeof line - 1, "%s", loc.ptr_to.line);
        TRIM_AT(line, '\n');

        printf("%s | %.*s\n", prefix, (int) sizeof line, line);
        printf("%*s | ", prefix_len, "");
        for (int i = 0; i < loc.number_of.offset && i < (int) sizeof line; i++) {
                putchar(' ');
        }
        for (int i = 0; i < underline_chars && i < (int) sizeof line; i++) {
                putchar('^');
        }
        printf("\n");
}

#define LOL_DEFINE_REGEX_WRAPPERS(name, ...)                                              \
        regex_t *name##_get_regex()                                                       \
        {                                                                                 \
                static bool init = false;                                                 \
                static regex_t reg;                                                       \
                if (init) return &reg;                                                    \
                int flags = REG_EXTENDED | /* Use POSIX Extended RE */                    \
                            REG_ICASE;     /* Do not differentiate case */                \
                int errcode;                                                              \
                char *regex = LOL_GET_REGEX(name, __VA_ARGS__);                           \
                if ((errcode = regcomp(&reg, regex, flags))) {                            \
                        char errbuf[1024];                                                \
                        regerror(errcode, &reg, errbuf, sizeof errbuf);                   \
                        panic("regex: %s\n\t\t-> in %s: `%s`\n\n", errbuf, #name, regex); \
                        exit(1);                                                          \
                }                                                                         \
                init = true;                                                              \
                return &reg;                                                              \
        }

LIST_OF_LEXEMES(LOL_DEFINE_REGEX_WRAPPERS)

#define LOL_REGEX_MATCH_OR_ELSE(name, ...)                                      \
        if (regex_match(loc->ptr_to.line, name##_get_regex(), &len)) {          \
                Lex_Loc current_loc = *loc;                                     \
                /* avance by 1 char*/                                           \
                loc->ptr_to.lexeme += len;                                      \
                loc->number_of.offset += len;                                   \
                return LEXEME(.length   = len,                                  \
                              .location = current_loc,                          \
                              .type     = LOL_TO_ENUM_NAME(name, __VA_ARGS__)); \
        }

static bool
regex_match(const char *text, regex_t *regex, int *match_len)
{
        regmatch_t pmatch;
        if (regexec(regex, text, 1, &pmatch, 0)) return false;
        assert(pmatch.rm_so == 0);
        *match_len = pmatch.rm_eo;
        return true;
}

Lexeme
compiler_get_lexeme(Lex_Loc *loc)
{
repeat:
        if (!compiler_is_loc_valid(*loc)) panic("Invalid location: locators are null\n");

        char current_char = loc->ptr_to.line[loc->number_of.offset];

        if (current_char == '\n') {
                // avance by 1 char and jump to the new line
                loc->ptr_to.line   = &loc->ptr_to.line[loc->number_of.offset + 1];
                loc->ptr_to.lexeme = loc->ptr_to.line;
                loc->number_of.line += 1;
                loc->number_of.offset = 0;
                goto repeat;
        }

        if (isspace(current_char)) {
                // avance by 1 char
                loc->ptr_to.lexeme += 1;
                loc->number_of.offset += 1;
                goto repeat;
        }

        int len;
        LIST_OF_LEXEMES(LOL_REGEX_MATCH_OR_ELSE)

        // This case is already covered by the regex if END_OF_FILE regex is "$"
        if (current_char == '\0' || current_char == EOF) {
                return (Lexeme) {
                        .location = *loc,
                        .type     = END_OF_FILE,
                        .length   = 0,
                };
        }


        compiler_report_loc(*loc, 1);
        panic("Branch not implemented for lexeme at line %d, offset %d\n", loc->number_of.line, loc->number_of.offset);
}
