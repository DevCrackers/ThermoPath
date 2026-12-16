
#ifndef PARSER_H
#define PARSER_H

#include "ast.h"
#include "lexer.h"

typedef struct {
    Lexer lexer;
    Token current_token;
    int had_error;
} Parser;

/* Initialize the parser */
void parser_init(Parser *parser, const char *source);

/* Parse the complete ThermoPath program */
ProgramNode *parser_parse(Parser *parser);

#endif
