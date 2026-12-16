
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "engine.h"

static const ZoneNode *find_zone(const ProgramNode *program, const char *name)
{
    for (size_t i = 0; i < program->zone_count; i++) {
        if (strcmp(program->zones[i].name, name) == 0) {
            return &program->zones[i];
        }
    }

    return NULL;
}

static double value_of(const double *temps, TacOperand op)
{
    return op.is_temp ? temps[op.temp] : op.value;
}

static int add_violation(EvalResult *result, const char *route,
                         const char *zone, const char *rule,
                         double value, double limit)
{
    Violation *grown = realloc(result->violations,
                               (result->violation_count + 1) *
                               sizeof(Violation));

    if (grown == NULL) {
        fprintf(stderr, "Memory allocation failed.\n");
        return 0;
    }

    result->violations = grown;
    result->violations[result->violation_count++] =
        (Violation){route, zone, rule, value, limit};

    return 1;
}

int engine_run(const TacProgram *tac, const ProgramNode *program,
               EvalResult *result)
{
    memset(result, 0, sizeof(*result));
    result->recommended = -1;
    result->least_bad = -1;

    double *temps = calloc(tac->temp_count > 0 ? tac->temp_count : 1,
                           sizeof(double));
    result->routes = calloc(program->route_count > 0
                                ? program->route_count : 1,
                            sizeof(RouteResult));

    if (temps == NULL || result->routes == NULL) {
        fprintf(stderr, "Memory allocation failed.\n");
        free(temps);
        return 0;
    }

    RouteResult *current = NULL;

    for (size_t pc = 0; pc < tac->count; pc++) {
        const TacInstr *in = &tac->code[pc];
        double a = value_of(temps, in->a);
        double b = value_of(temps, in->b);

        switch (in->op) {
            case TAC_ROUTE_BEGIN:
                current = &result->routes[result->route_count++];
                current->name = in->name;
                break;

            case TAC_COPY:
                temps[in->dest] = a;
                break;

            case TAC_LOAD: {
                const ZoneNode *zone = find_zone(program, in->name);

                if (zone == NULL) {
                    fprintf(stderr, "Runtime error: unknown zone \"%s\".\n",
                            in->name);
                    free(temps);
                    return 0;
                }

                if (strcmp(in->field, "heat") == 0) {
                    temps[in->dest] = zone->heat;
                } else if (strcmp(in->field, "shade") == 0) {
                    temps[in->dest] = zone->shade;
                } else {
                    temps[in->dest] = zone->water_available ? 1.0 : 0.0;
                }
                break;
            }

            case TAC_ADD: temps[in->dest] = a + b; break;
            case TAC_SUB: temps[in->dest] = a - b; break;
            case TAC_MUL: temps[in->dest] = a * b; break;

            case TAC_CHECK_GT:
            case TAC_CHECK_LT: {
                int violated = in->op == TAC_CHECK_GT ? a > b : a < b;

                if (violated) {
                    current->violation_count++;

                    if (!add_violation(result, current->name, in->name,
                                       in->field, a, b)) {
                        free(temps);
                        return 0;
                    }
                }
                break;
            }

            case TAC_ROUTE_END:
                current->score = b > 0 ? a / b : 0;
                break;
        }
    }

    free(temps);

    /* Pick the valid route with the highest score */
    for (size_t i = 0; i < result->route_count; i++) {
        RouteResult *r = &result->routes[i];

        if (r->violation_count == 0 &&
            (result->recommended < 0 ||
             r->score > result->routes[result->recommended].score)) {
            result->recommended = (int)i;
        }

        if (result->least_bad < 0 ||
            r->violation_count <
                result->routes[result->least_bad].violation_count) {
            result->least_bad = (int)i;
        }
    }

    return 1;
}

void engine_print_report(const EvalResult *result)
{
    printf("%-16s %-8s %-10s %s\n", "ROUTE", "SCORE", "VIOLATIONS", "STATUS");

    for (size_t i = 0; i < result->route_count; i++) {
        const RouteResult *r = &result->routes[i];

        printf("%-16s %-8.2f %-10d %s\n", r->name, r->score,
               r->violation_count, r->violation_count == 0 ? "VALID" : "INVALID");
    }

    if (result->violation_count > 0) {
        printf("\nViolations:\n");

        for (size_t i = 0; i < result->violation_count; i++) {
            const Violation *v = &result->violations[i];

            printf("  %s: zone %s breaks %s (value %g, limit %g)\n",
                   v->route, v->zone, v->rule, v->value, v->limit);
        }
    }

    printf("\n");

    if (result->recommended >= 0) {
        printf("Recommended route: %s\n",
               result->routes[result->recommended].name);
    } else if (result->least_bad >= 0) {
        printf("No route satisfies the policy. Fewest violations: %s\n",
               result->routes[result->least_bad].name);
    }
}

void engine_free(EvalResult *result)
{
    free(result->routes);
    free(result->violations);
    memset(result, 0, sizeof(*result));
}
