#include "compiler.h"

#include <assert.h>
#include <stdarg.h>

int
main(__unused int argc, __unused char **argv)
{
        char *file_contents = read_entire_file("./test.lu");
        assert(file_contents != NULL);

        Lex_Loc loc = compiler_start_lexer(file_contents);
        while (true) {
                Lexeme lex = compiler_get_lexeme(&loc);
                compiler_print_lexeme(lex);

                if (lex.type == END_OF_FILE) break;
        }

        return 0;
}
