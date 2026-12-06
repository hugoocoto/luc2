#include "helpers.h"
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *
str_to_cstr(const char *str, int len)
{
        // I hope malloc doesn't fail
        return memcpy(calloc(1, len + 1), str, len);
}

char *
format(const char *fmt, ...)
{
        char *ret;
        va_list ap;
        va_start(ap, fmt);
        vasprintf(&ret, fmt, ap);
        va_end(ap);
        if (ret == NULL) {
                perror("vasprintf");
        }
        return ret;
}

char *
read_entire_file_opened(FILE *f)
{
        // get file size
        fseek(f, 0, SEEK_END);
        long size = ftell(f);
        if (size < 0) {
                perror("ftell");
                return NULL;
        }
        fseek(f, 0, SEEK_SET);

        char *content = calloc(1, size + 1);
        if (content == NULL) {
                perror("malloc");
                return NULL;
        }

        if ((long) fread(content, 1, size, f) != size) {
                perror("fread");
                return NULL;
        }

        return content;
}

char *
read_entire_file(const char *path)
{
        FILE *f = fopen(path, "r");
        if (f == NULL) {
                perror("fopen");
                return NULL;
        }

        char *ret = read_entire_file_opened(f);
        fclose(f);
        return ret;
}
