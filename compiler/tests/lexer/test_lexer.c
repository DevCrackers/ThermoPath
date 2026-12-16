
#include <stdio.h>
#include <stdlib.h>

#include "lexer.h"

#define MAX_SOURCE_SIZE 65536

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <source.thp>\n", argv[0]);
        return 1;
    }

    FILE *file = fopen(argv[1], "r");

    if (file == NULL) {
        perror("Could not open source file");
        return 1;
    }

    char *source = malloc(MAX_SOURCE_SIZE);

    if (source == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        fclose(file);
        return 1;
    }

    size_t size = fread(source, 1, MAX_SOURCE_SIZE - 1, file);

    if (ferror(file)) {
        fprintf(stderr, "Error reading source file\n");
        free(source);
        fclose(file);
        return 1;
    }

    source[size] = '\0';
    fclose(file);

    Lexer lexer;
    lexer_init(&lexer, source);

    printf("\n========== THERMOPATH LEXER ==========\n\n");

    int error_count = 0;

    while (1) {
        Token token = lexer_next(&lexer);

        printf("%-18s | %-20s | Line: %d | Column: %d\n",
               token_type_name(token.type),
               token.lexeme,
               token.line,
               token.column);

        if (token.type == TOK_ERROR) {
            error_count++;
        }

        if (token.type == TOK_EOF) {
            break;
        }
    }

    printf("\n======================================\n");
    printf("Lexical errors: %d\n", error_count);

    free(source);

    return error_count == 0 ? 0 : 1;
}
