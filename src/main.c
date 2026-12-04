#include "helpers.h"
#include "parser.h"

#include <assert.h>
#include <stdarg.h>

int
main(__unused int argc, __unused char **argv)
{
        char *file_contents = read_entire_file("./test.lu");
        assert(file_contents != NULL);

        Lex_Loc loc = lexer_start(file_contents);

        // while (true) {
        //         Lexeme lex = lexer_get_and_consume(&loc);
        //         lexer_print_lexeme(lex);
        //
        //         if (lex.type == END_OF_FILE) break;
        // }

        __unused Node *root = parser_start(loc, NULL);
        parser_print_ast(root);

        free(file_contents);

        return 0;
}
