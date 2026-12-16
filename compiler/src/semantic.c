
#include <stdio.h>
#include <string.h>

#include "semantic.h"

static const char *kind_name(SymbolKind kind)
{
    switch (kind) {
        case SYM_ZONE:   return "ZONE";
        case SYM_ROUTE:  return "ROUTE";
        case SYM_POLICY: return "POLICY";
    }

    return "?";
}

/* Find a symbol by name and kind. Returns NULL if not found. */
static Symbol *lookup(SymbolTable *table, const char *name, SymbolKind kind)
{
    for (int i = 0; i < table->count; i++) {
        if (table->symbols[i].kind == kind &&
            strcmp(table->symbols[i].name, name) == 0) {
            return &table->symbols[i];
        }
    }

    return NULL;
}

/* Add a symbol. Returns 1 on success, 0 on duplicate or full table. */
static int declare(SymbolTable *table, const char *name, SymbolKind kind,
                   int *errors)
{
    if (lookup(table, name, kind) != NULL) {
        fprintf(stderr, "Semantic error: %s \"%s\" is declared more "
                        "than once.\n", kind_name(kind), name);
        (*errors)++;
        return 0;
    }

    if (table->count >= MAX_SYMBOLS) {
        fprintf(stderr, "Semantic error: too many declarations "
                        "(limit %d).\n", MAX_SYMBOLS);
        (*errors)++;
        return 0;
    }

    table->symbols[table->count].name = name;
    table->symbols[table->count].kind = kind;
    table->symbols[table->count].used = 0;
    table->count++;

    return 1;
}

int semantic_analyze(const ProgramNode *program, SymbolTable *table)
{
    int errors = 0;

    table->count = 0;

    /* ---- Zones ---- */
    if (program->zone_count == 0) {
        fprintf(stderr, "Semantic error: at least one zone must be "
                        "declared.\n");
        errors++;
    }

    for (size_t i = 0; i < program->zone_count; i++) {
        const ZoneNode *zone = &program->zones[i];

        declare(table, zone->name, SYM_ZONE, &errors);

        if (zone->heat < 0) {
            fprintf(stderr, "Semantic error: zone \"%s\" has negative "
                            "HEAT (%.1f).\n", zone->name, zone->heat);
            errors++;
        }

        if (zone->shade < 0 || zone->shade > 100) {
            fprintf(stderr, "Semantic error: zone \"%s\" has SHADE %.1f, "
                            "must be between 0 and 100.\n",
                    zone->name, zone->shade);
            errors++;
        }
    }

    /* ---- Routes ---- */
    if (program->route_count == 0) {
        fprintf(stderr, "Semantic error: EVALUATE ALL_ROUTES needs at "
                        "least one route.\n");
        errors++;
    }

    for (size_t i = 0; i < program->route_count; i++) {
        const RouteNode *route = &program->routes[i];

        declare(table, route->name, SYM_ROUTE, &errors);

        for (size_t j = 0; j < route->zone_count; j++) {
            Symbol *zone = lookup(table, route->zone_names[j], SYM_ZONE);

            if (zone == NULL) {
                fprintf(stderr, "Semantic error: route \"%s\" uses "
                                "undeclared zone \"%s\".\n",
                        route->name, route->zone_names[j]);
                errors++;
            } else {
                zone->used = 1;
            }
        }
    }

    /* ---- Policy ---- */
    const PolicyNode *policy = &program->policy;

    declare(table, policy->name, SYM_POLICY, &errors);

    if (policy->max_heat < 0) {
        fprintf(stderr, "Semantic error: policy \"%s\" has negative "
                        "MAX_HEAT.\n", policy->name);
        errors++;
    }

    if (policy->min_shade < 0 || policy->min_shade > 100) {
        fprintf(stderr, "Semantic error: policy \"%s\" has MIN_SHADE "
                        "%.1f, must be between 0 and 100.\n",
                policy->name, policy->min_shade);
        errors++;
    }

    /* ---- Evaluate ---- */
    if (lookup(table, program->evaluation_policy, SYM_POLICY) == NULL) {
        fprintf(stderr, "Semantic error: EVALUATE uses undeclared "
                        "policy \"%s\".\n", program->evaluation_policy);
        errors++;
    }

    /* ---- Warnings ---- */
    for (int i = 0; i < table->count; i++) {
        if (table->symbols[i].kind == SYM_ZONE && !table->symbols[i].used) {
            fprintf(stderr, "Warning: zone \"%s\" is never used by a "
                            "route.\n", table->symbols[i].name);
        }
    }

    return errors;
}

void symtab_print(const SymbolTable *table)
{
    printf("%-4s %-8s %s\n", "#", "KIND", "NAME");

    for (int i = 0; i < table->count; i++) {
        printf("%-4d %-8s %s\n", i,
               kind_name(table->symbols[i].kind),
               table->symbols[i].name);
    }
}
