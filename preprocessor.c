/*
 * User-defined C preprocessor
 *   1. removes comments
 *   2. includes header files:  #include "file.h"
 *   3. replaces macros:        #define NAME value
 */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LINE_SIZE   1024
#define NAME_SIZE   32
#define VALUE_SIZE  128
#define MAX_MACROS  100
#define MAX_DEPTH   10

struct macro {
    char name[NAME_SIZE];
    char value[VALUE_SIZE];
    int in_use;     /* set while expanding, so a macro cannot expand itself */
};

static struct macro macros[MAX_MACROS];
static int macro_count;

static void error(const char *file, int line, const char *message)
{
    fprintf(stderr, "%s:%d: error: %s\n", file, line, message);
    exit(1);
}

static char *skip_spaces(char *s)
{
    while (isspace((unsigned char)*s))
        s++;
    return s;
}

/* Returns the length of the "string" or 'c' literal starting at s. */
static size_t quoted_length(const char *s)
{
    size_t i = 1;

    while (s[i] != '\0' && s[i] != s[0]) {
        if (s[i] == '\\' && s[i + 1] != '\0')
            i++;
        i++;
    }
    return s[i] == '\0' ? i : i + 1;
}

/* Removes comments from one line. in_comment remembers an open comment
   from one line to the next. */
static void remove_comments(char *line, int *in_comment)
{
    char *read = line;
    char *write = line;

    while (*read != '\0') {
        if (*in_comment) {
            if (read[0] == '*' && read[1] == '/') {
                *in_comment = 0;
                read += 2;
            } else {
                read++;
            }
        } else if (read[0] == '/' && read[1] == '/') {
            break;
        } else if (read[0] == '/' && read[1] == '*') {
            *in_comment = 1;
            *write++ = ' ';
            read += 2;
        } else if (*read == '"' || *read == '\'') {
            size_t length = quoted_length(read);
            memmove(write, read, length);
            write += length;
            read += length;
        } else {
            *write++ = *read++;
        }
    }
    *write = '\0';
}

static struct macro *find_macro(const char *name, size_t length)
{
    int i;

    for (i = 0; i < macro_count; i++) {
        if (strlen(macros[i].name) == length &&
            strncmp(macros[i].name, name, length) == 0)
            return &macros[i];
    }
    return NULL;
}

/* Handles the text after #define, for example "MAX 10". */
static void add_macro(char *text, const char *file, int line)
{
    struct macro *m;
    char *value;
    size_t length = 0;
    size_t end;

    while (isalnum((unsigned char)text[length]) || text[length] == '_')
        length++;
    if (length == 0 || isdigit((unsigned char)text[0]))
        error(file, line, "invalid macro name");
    if (length >= NAME_SIZE)
        error(file, line, "macro name is too long");
    if (text[length] == '(')
        error(file, line, "macros with arguments are not supported");

    value = skip_spaces(text + length);
    end = strlen(value);
    while (end > 0 && isspace((unsigned char)value[end - 1]))
        value[--end] = '\0';
    if (end >= VALUE_SIZE)
        error(file, line, "macro value is too long");

    m = find_macro(text, length);
    if (m == NULL) {
        if (macro_count == MAX_MACROS)
            error(file, line, "too many macros");
        m = &macros[macro_count++];
        memcpy(m->name, text, length);
        m->name[length] = '\0';
    }
    strcpy(m->value, value);
}

/* Prints text, replacing each macro name with its value. */
static void expand_macros(const char *text)
{
    while (*text != '\0') {
        size_t length = 1;

        if (*text == '"' || *text == '\'') {
            length = quoted_length(text);
        } else if (isalnum((unsigned char)*text) || *text == '_') {
            struct macro *m;

            while (isalnum((unsigned char)text[length]) || text[length] == '_')
                length++;
            m = find_macro(text, length);
            if (m != NULL && !m->in_use) {
                m->in_use = 1;
                expand_macros(m->value);
                m->in_use = 0;
                text += length;
                continue;
            }
        }
        printf("%.*s", (int)length, text);
        text += length;
    }
}

static void process_file(const char *file, int depth);

/* Handles the text after #include. */
static void include_file(char *text, const char *file, int line, int depth)
{
    char path[LINE_SIZE];
    char *end;
    const char *slash = strrchr(file, '/');
    int folder_length = slash ? (int)(slash - file) + 1 : 0;

    if (*text == '<') {         /* system header: leave it for the compiler */
        printf("#include %s\n", text);
        return;
    }
    end = *text == '"' ? strchr(text + 1, '"') : NULL;
    if (end == NULL)
        error(file, line, "expected #include \"file\" or <file>");
    if (depth == MAX_DEPTH)
        error(file, line, "too many nested includes");
    *end = '\0';

    /* Look in the same folder as the current file. */
    if (snprintf(path, sizeof path, "%.*s%s", folder_length, file, text + 1)
            >= (int)sizeof path)
        error(file, line, "include path is too long");
    process_file(path, depth + 1);
}

static void process_file(const char *file, int depth)
{
    char line[LINE_SIZE];
    int number = 0;
    int in_comment = 0;
    FILE *fp = fopen(file, "r");

    if (fp == NULL) {
        perror(file);
        exit(1);
    }

    while (fgets(line, sizeof line, fp) != NULL) {
        char *text;

        number++;
        if (strchr(line, '\n') == NULL && !feof(fp))
            error(file, number, "line is too long");
        line[strcspn(line, "\r\n")] = '\0';

        remove_comments(line, &in_comment);
        if (line[0] != '\0' && line[strlen(line) - 1] == '\\')
            error(file, number, "lines ending in \\ are not supported");

        text = skip_spaces(line);
        if (*text != '#') {
            expand_macros(line);
            putchar('\n');
            continue;
        }

        text = skip_spaces(text + 1);
        if (strncmp(text, "define", 6) == 0 && isspace((unsigned char)text[6]))
            add_macro(skip_spaces(text + 6), file, number);
        else if (strncmp(text, "include", 7) == 0)
            include_file(skip_spaces(text + 7), file, number, depth);
        else
            error(file, number, "only #define and #include are supported");
    }

    if (in_comment)
        error(file, number, "comment is not closed");
    fclose(fp);
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s file.c > file.i\n", argv[0]);
        return 1;
    }
    process_file(argv[1], 0);
    return 0;
}
