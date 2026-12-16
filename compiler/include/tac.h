
#ifndef TAC_H
#define TAC_H

#include <stddef.h>

#include "ast.h"

/* Three-Address Code instructions */
typedef enum {
    TAC_ROUTE_BEGIN,   /* start evaluating route `name`            */
    TAC_COPY,          /* dest = a                                 */
    TAC_LOAD,          /* dest = zone `name`.`field`               */
    TAC_ADD,           /* dest = a + b                             */
    TAC_SUB,           /* dest = a - b                             */
    TAC_MUL,           /* dest = a * b                             */
    TAC_CHECK_GT,      /* if a > b: violation `field` in zone `name` */
    TAC_CHECK_LT,      /* if a < b: violation `field` in zone `name` */
    TAC_ROUTE_END      /* route `name` score = a / b               */
} TacOp;

/* An operand is either a temporary (t3) or a constant (40) */
typedef struct {
    int is_temp;
    int temp;
    double value;
} TacOperand;

typedef struct {
    TacOp op;
    int dest;
    TacOperand a;
    TacOperand b;
    const char *name;   /* route or zone name (points into the AST) */
    const char *field;  /* zone field for LOAD, rule name for CHECK */
} TacInstr;

typedef struct {
    TacInstr *code;
    size_t count;
    size_t capacity;
    int temp_count;
} TacProgram;

/* Lower the EVALUATE statement into TAC. Returns 1 on success. */
int tac_generate(const ProgramNode *program, TacProgram *tac);

void tac_print(const TacProgram *tac);

void tac_free(TacProgram *tac);

#endif
