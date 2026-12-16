
#ifndef ENGINE_H
#define ENGINE_H

#include <stddef.h>

#include "ast.h"
#include "tac.h"

typedef struct {
    const char *route;
    const char *zone;
    const char *rule;
    double value;   /* the zone's value */
    double limit;   /* the policy's limit */
} Violation;

typedef struct {
    const char *name;
    double score;
    int violation_count;
} RouteResult;

typedef struct {
    RouteResult *routes;
    size_t route_count;

    Violation *violations;
    size_t violation_count;

    int recommended;   /* index into routes, or -1 if no route is valid */
    int least_bad;     /* route with fewest violations (used when none valid) */
} EvalResult;

/* Run the TAC program. Returns 1 on success. */
int engine_run(const TacProgram *tac, const ProgramNode *program,
               EvalResult *result);

void engine_print_report(const EvalResult *result);

void engine_free(EvalResult *result);

#endif
