
#ifndef LEXER_H
#define LEXER_H

#include "token.h"

typedef struct {
    const char *source;
    int position;
    int line;
    int column;
} Lexer;

/* Initialize the lexer */
void lexer_init(Lexer *lexer, const char *source);

/* Read and return the next token */
Token lexer_next(Lexer *lexer);

#endif
