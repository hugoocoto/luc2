#include "compiler.h"
#include "helpers.h"
#include "lexer.h"

#include <assert.h>
#include <stdarg.h>

int
main(__unused int argc, __unused char **argv)
{
        char *file_contents = read_entire_file("./test.lu");
        assert(file_contents != NULL);

        Lex_Loc loc = lexer_start(file_contents);

#if defined(JUST_PRINT_LEXEMES)
        while (true) {
                Lexeme lex = lexer_get_and_consume(&loc);
                lexer_print_lexeme(lex);

                if (lex.type == END_OF_FILE) break;
        }

#else
        __unused Node *root = parser_start(loc, NULL);
        // parser_print_ast(root);

#endif
        free(file_contents);

        return 0;
}
