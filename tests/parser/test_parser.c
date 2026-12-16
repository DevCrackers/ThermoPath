
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"

int main(void)
{
    const char *source =
        "THERMOPATH \"CampusRoute\";\n"
        "CITY \"GreenCity\";\n"

        "ZONE \"Campus\" {\n"
        "    HEAT 38;\n"
        "    SHADE 70;\n"
        "    WATER YES;\n"
        "}\n"

        "ZONE \"Park\" {\n"
        "    HEAT 32;\n"
        "    SHADE 85;\n"
        "    WATER YES;\n"
        "}\n"

        "ROUTE \"RouteA\" VIA (\"Campus\", \"Park\");\n";

    Parser parser;
    parser_init(&parser, source);

    ProgramNode *program = parser_parse(&parser);

    if (program == NULL) {
        printf("Parser test FAILED.\n");
        return 1;
    }

    int passed = 1;

    if (program->zone_count != 2) {
        printf("Zone count test FAILED.\n");
        passed = 0;
    }

    if (program->route_count != 1) {
        printf("Route count test FAILED.\n");
        passed = 0;
    }

    if (program->route_count == 1) {
        RouteNode *route = &program->routes[0];

        if (strcmp(route->name, "RouteA") != 0 ||
            route->zone_count != 2 ||
            strcmp(route->zone_names[0], "Campus") != 0 ||
            strcmp(route->zone_names[1], "Park") != 0) {

            printf("Route content test FAILED.\n");
            passed = 0;
        }
    }

    ast_free_program(program);

    if (passed) {
        printf("\nAll parser tests PASSED!\n");
        return 0;
    }

    printf("\nSome parser tests FAILED!\n");
    return 1;
}
