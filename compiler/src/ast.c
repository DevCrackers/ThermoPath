
#include <stdio.h>
#include <stdlib.h>

#include "ast.h"

ProgramNode *ast_create_program(void)
{
    return calloc(1, sizeof(ProgramNode));
}

void ast_free_program(ProgramNode *program)
{
    if (program == NULL) {
        return;
    }

    free(program->program_name);
    free(program->city_name);
    free(program->evaluation_policy);

    for (size_t i = 0; i < program->zone_count; i++) {
        free(program->zones[i].name);
    }

    free(program->zones);

    for (size_t i = 0; i < program->route_count; i++) {
        free(program->routes[i].name);

        for (size_t j = 0; j < program->routes[i].zone_count; j++) {
            free(program->routes[i].zone_names[j]);
        }

        free(program->routes[i].zone_names);
    }

    free(program->routes);

    free(program->policy.name);

    free(program);
}

void ast_print(const ProgramNode *program)
{
    printf("Program \"%s\"\n", program->program_name);
    printf("|-- City \"%s\"\n", program->city_name);

    for (size_t i = 0; i < program->zone_count; i++) {
        const ZoneNode *zone = &program->zones[i];

        printf("|-- Zone \"%s\"  heat=%.1f  shade=%.1f  water=%s\n",
               zone->name, zone->heat, zone->shade,
               zone->water_available ? "YES" : "NO");
    }

    for (size_t i = 0; i < program->route_count; i++) {
        const RouteNode *route = &program->routes[i];

        printf("|-- Route \"%s\"  via ", route->name);

        for (size_t j = 0; j < route->zone_count; j++) {
            printf("%s%s", route->zone_names[j],
                   j + 1 < route->zone_count ? " -> " : "\n");
        }
    }

    printf("|-- Policy \"%s\"  max_heat=%.1f  min_shade=%.1f  "
           "require_water=%s\n",
           program->policy.name, program->policy.max_heat,
           program->policy.min_shade,
           program->policy.require_water ? "YES" : "NO");

    printf("`-- Evaluate ALL_ROUTES using \"%s\"\n",
           program->evaluation_policy);
}
