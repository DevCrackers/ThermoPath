
#include <stdio.h>
#include <stdlib.h>

#include "tac.h"

static TacOperand temp(int t)
{
    TacOperand op = {1, t, 0.0};
    return op;
}

static TacOperand constant(double value)
{
    TacOperand op = {0, 0, value};
    return op;
}

static int new_temp(TacProgram *tac)
{
    return tac->temp_count++;
}

/* Append one instruction. Returns 0 if memory runs out. */
static int emit(TacProgram *tac, TacOp op, int dest,
                TacOperand a, TacOperand b,
                const char *name, const char *field)
{
    if (tac->count == tac->capacity) {
        size_t new_capacity = tac->capacity == 0 ? 64 : tac->capacity * 2;
        TacInstr *new_code = realloc(tac->code,
                                     new_capacity * sizeof(TacInstr));

        if (new_code == NULL) {
            fprintf(stderr, "Memory allocation failed.\n");
            return 0;
        }

        tac->code = new_code;
        tac->capacity = new_capacity;
    }

    TacInstr *instr = &tac->code[tac->count++];

    instr->op = op;
    instr->dest = dest;
    instr->a = a;
    instr->b = b;
    instr->name = name;
    instr->field = field;

    return 1;
}

/* Emit the checks and score for one zone on a route.
   zone_score = 0.5 * shade + 20 * water + 1.5 * (50 - heat) */
static int gen_zone(TacProgram *tac, const PolicyNode *policy,
                    const char *zone, int score)
{
    TacOperand none = constant(0);

    int heat = new_temp(tac);
    int shade = new_temp(tac);
    int water = new_temp(tac);

    if (!emit(tac, TAC_LOAD, heat, none, none, zone, "heat") ||
        !emit(tac, TAC_LOAD, shade, none, none, zone, "shade") ||
        !emit(tac, TAC_LOAD, water, none, none, zone, "water")) {
        return 0;
    }

    /* Policy checks */
    if (!emit(tac, TAC_CHECK_GT, -1, temp(heat),
              constant(policy->max_heat), zone, "MAX_HEAT") ||
        !emit(tac, TAC_CHECK_LT, -1, temp(shade),
              constant(policy->min_shade), zone, "MIN_SHADE")) {
        return 0;
    }

    if (policy->require_water &&
        !emit(tac, TAC_CHECK_LT, -1, temp(water), constant(1),
              zone, "REQUIRE_WATER")) {
        return 0;
    }

    /* Comfort score */
    int t1 = new_temp(tac);
    int t2 = new_temp(tac);
    int t3 = new_temp(tac);
    int t4 = new_temp(tac);
    int t5 = new_temp(tac);
    int t6 = new_temp(tac);

    return emit(tac, TAC_MUL, t1, temp(shade), constant(0.5), NULL, NULL)
        && emit(tac, TAC_MUL, t2, temp(water), constant(20), NULL, NULL)
        && emit(tac, TAC_SUB, t3, constant(50), temp(heat), NULL, NULL)
        && emit(tac, TAC_MUL, t4, temp(t3), constant(1.5), NULL, NULL)
        && emit(tac, TAC_ADD, t5, temp(t1), temp(t2), NULL, NULL)
        && emit(tac, TAC_ADD, t6, temp(t5), temp(t4), NULL, NULL)
        && emit(tac, TAC_ADD, score, temp(score), temp(t6), NULL, NULL);
}

int tac_generate(const ProgramNode *program, TacProgram *tac)
{
    TacOperand none = constant(0);

    tac->code = NULL;
    tac->count = 0;
    tac->capacity = 0;
    tac->temp_count = 0;

    for (size_t i = 0; i < program->route_count; i++) {
        const RouteNode *route = &program->routes[i];
        int score = new_temp(tac);

        if (!emit(tac, TAC_ROUTE_BEGIN, -1, none, none, route->name, NULL) ||
            !emit(tac, TAC_COPY, score, constant(0), none, NULL, NULL)) {
            return 0;
        }

        for (size_t j = 0; j < route->zone_count; j++) {
            if (!gen_zone(tac, &program->policy,
                          route->zone_names[j], score)) {
                return 0;
            }
        }

        if (!emit(tac, TAC_ROUTE_END, -1, temp(score),
                  constant((double)route->zone_count), route->name, NULL)) {
            return 0;
        }
    }

    return 1;
}

static void print_operand(TacOperand op)
{
    if (op.is_temp) {
        printf("t%d", op.temp);
    } else {
        printf("%g", op.value);
    }
}

void tac_print(const TacProgram *tac)
{
    for (size_t i = 0; i < tac->count; i++) {
        const TacInstr *in = &tac->code[i];

        printf("%3zu: ", i);

        switch (in->op) {
            case TAC_ROUTE_BEGIN:
                printf("route_begin \"%s\"", in->name);
                break;

            case TAC_COPY:
                printf("    t%d = ", in->dest);
                print_operand(in->a);
                break;

            case TAC_LOAD:
                printf("    t%d = load %s.%s", in->dest, in->name, in->field);
                break;

            case TAC_ADD:
            case TAC_SUB:
            case TAC_MUL:
                printf("    t%d = ", in->dest);
                print_operand(in->a);
                printf(in->op == TAC_ADD ? " + " :
                       in->op == TAC_SUB ? " - " : " * ");
                print_operand(in->b);
                break;

            case TAC_CHECK_GT:
            case TAC_CHECK_LT:
                printf("    if ");
                print_operand(in->a);
                printf(in->op == TAC_CHECK_GT ? " > " : " < ");
                print_operand(in->b);
                printf(" violate %s at %s", in->field, in->name);
                break;

            case TAC_ROUTE_END:
                printf("route_end \"%s\" score = ", in->name);
                print_operand(in->a);
                printf(" / ");
                print_operand(in->b);
                break;
        }

        printf("\n");
    }
}

void tac_free(TacProgram *tac)
{
    free(tac->code);
    tac->code = NULL;
    tac->count = 0;
    tac->capacity = 0;
}
