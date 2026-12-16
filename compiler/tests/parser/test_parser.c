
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

        "ROUTE \"RouteA\" VIA (\"Campus\", \"Park\");\n"

        "POLICY \"SafeWalking\" {\n"
        "    MAX_HEAT 40;\n"
        "    MIN_SHADE 50;\n"
        "    REQUIRE_WATER YES;\n"
        "}\n"

        "EVALUATE ALL_ROUTES USING \"SafeWalking\";\n";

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

    if (strcmp(program->policy.name, "SafeWalking") != 0 ||
        program->policy.max_heat != 40 ||
        program->policy.min_shade != 50 ||
        program->policy.require_water != 1 ||
        strcmp(program->evaluation_policy, "SafeWalking") != 0) {

        printf("Policy / evaluate test FAILED.\n");
        passed = 0;
    }

    ast_free_program(program);

    /* Programs that must be rejected */
    const char *bad[] = {
        /* missing POLICY and EVALUATE */
        "THERMOPATH \"P\"; CITY \"C\";",
        /* extra tokens after EVALUATE */
        "THERMOPATH \"P\"; CITY \"C\";"
        "POLICY \"S\" { MAX_HEAT 1; MIN_SHADE 1; REQUIRE_WATER NO; }"
        "EVALUATE ALL_ROUTES USING \"S\"; ZONE",
        /* route with only one zone */
        "THERMOPATH \"P\"; CITY \"C\"; ROUTE \"R\" VIA (\"A\");"
    };

    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); i++) {
        Parser bad_parser;
        parser_init(&bad_parser, bad[i]);

        ProgramNode *result = parser_parse(&bad_parser);

        if (result != NULL) {
            printf("Rejection test %zu FAILED.\n", i + 1);
            ast_free_program(result);
            passed = 0;
        }
    }

    if (passed) {
        printf("\nAll parser tests PASSED!\n");
        return 0;
    }

    printf("\nSome parser tests FAILED!\n");
    return 1;
}
