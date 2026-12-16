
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
