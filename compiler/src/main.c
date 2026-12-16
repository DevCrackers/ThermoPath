
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "engine.h"
#include "lexer.h"
#include "parser.h"
#include "semantic.h"
#include "tac.h"

/* Read a whole file (or stdin when path is "-") into memory */
static char *read_source(const char *path)
{
    FILE *file = strcmp(path, "-") == 0 ? stdin : fopen(path, "rb");

    if (file == NULL) {
        perror(path);
        return NULL;
    }

    size_t size = 0;
    size_t capacity = 4096;
    char *buffer = malloc(capacity);

    while (buffer != NULL) {
        size += fread(buffer + size, 1, capacity - size - 1, file);

        if (size < capacity - 1) {
            break;
        }

        capacity *= 2;
        char *grown = realloc(buffer, capacity);

        if (grown == NULL) {
            free(buffer);
        }

        buffer = grown;
    }

    if (buffer != NULL) {
        buffer[size] = '\0';
    } else {
        fprintf(stderr, "Memory allocation failed.\n");
    }

    if (file != stdin) {
        fclose(file);
    }

    return buffer;
}

static void section(const char *title)
{
    printf("\n========== %s ==========\n", title);
}

static void print_tokens(const char *source)
{
    Lexer lexer;
    lexer_init(&lexer, source);

    Token token;

    do {
        token = lexer_next(&lexer);
        printf("%-14s %-20s %d:%d\n", token_type_name(token.type),
               token.lexeme, token.line, token.column);
    } while (token.type != TOK_EOF && token.type != TOK_ERROR);
}

int main(int argc, char *argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <file.thp | ->\n", argv[0]);
        return 2;
    }

    char *source = read_source(argv[1]);

    if (source == NULL) {
        return 2;
    }

    /* 1. Lexical analysis */
    section("TOKENS");
    print_tokens(source);

    /* 2-3. Syntax analysis and AST */
    Parser parser;
    parser_init(&parser, source);
    ProgramNode *program = parser_parse(&parser);

    if (program == NULL) {
        fprintf(stderr, "Compilation stopped: syntax errors.\n");
        free(source);
        return 1;
    }

    section("AST");
    ast_print(program);

    /* 4. Semantic analysis */
    SymbolTable table;
    int errors = semantic_analyze(program, &table);

    section("SYMBOL TABLE");
    symtab_print(&table);

    if (errors > 0) {
        fprintf(stderr, "Compilation stopped: %d semantic error(s).\n",
                errors);
        ast_free_program(program);
        free(source);
        return 1;
    }

    /* 5. Intermediate code */
    TacProgram tac;
    EvalResult result;
    int exit_code = 1;

    if (tac_generate(program, &tac)) {
        section("THREE-ADDRESS CODE");
        tac_print(&tac);

        /* 6. Execution */
        if (engine_run(&tac, program, &result)) {
            section("EVALUATION");
            printf("Policy: %s\n\n", program->policy.name);
            engine_print_report(&result);
            exit_code = 0;
        }

        engine_free(&result);
    }

    tac_free(&tac);
    ast_free_program(program);
    free(source);

    return exit_code;
}
