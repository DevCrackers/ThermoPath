
#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"

#define MAX_SYMBOLS 256

typedef enum {
    SYM_ZONE,
    SYM_ROUTE,
    SYM_POLICY
} SymbolKind;

typedef struct {
    const char *name;   /* points into the AST, not owned */
    SymbolKind kind;
    int used;           /* zone referenced by at least one route */
} Symbol;

typedef struct {
    Symbol symbols[MAX_SYMBOLS];
    int count;
} SymbolTable;

/* Fill the symbol table and check the semantic rules.
   Prints every error and warning. Returns the number of errors. */
int semantic_analyze(const ProgramNode *program, SymbolTable *table);

/* Print the symbol table */
void symtab_print(const SymbolTable *table);

#endif
