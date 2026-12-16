
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"

/* =========================================
   1. BASIC PARSER FUNCTIONS
   ========================================= */

/* Move to the next token */
static void advance(Parser *parser)
{
    parser->current_token = lexer_next(&parser->lexer);

    if (parser->current_token.type == TOK_ERROR) {
        fprintf(stderr,
                "Lexical error at line %d, column %d: %s\n",
                parser->current_token.line,
                parser->current_token.column,
                parser->current_token.lexeme);

        parser->had_error = 1;
    }
}

/* Initialize parser */
void parser_init(Parser *parser, const char *source)
{
    lexer_init(&parser->lexer, source);
    parser->had_error = 0;
    advance(parser);
}

/* Check and consume expected token */
static int consume(Parser *parser, TokenType expected,
                   const char *message)
{
    if (parser->current_token.type == expected) {
        advance(parser);
        return !parser->had_error;
    }

    fprintf(stderr,
            "Parser error at line %d, column %d: %s\n",
            parser->current_token.line,
            parser->current_token.column,
            message);

    parser->had_error = 1;
    return 0;
}

/* Copy token lexeme into allocated memory */
static char *copy_lexeme(Token token)
{
    size_t length = strlen(token.lexeme);

    char *copy = malloc(length + 1);

    if (copy == NULL) {
        fprintf(stderr, "Memory allocation failed.\n");
        return NULL;
    }

    memcpy(copy, token.lexeme, length + 1);

    return copy;
}

/* =========================================
   2. VALUE PARSING FUNCTIONS
   ========================================= */

/* Parse numeric value */
static int expect_number(Parser *parser, double *value,
                         const char *message)
{
    if (parser->current_token.type != TOK_NUMBER) {
        fprintf(stderr,
                "Parser error at line %d, column %d: %s\n",
                parser->current_token.line,
                parser->current_token.column,
                message);

        parser->had_error = 1;
        return 0;
    }

    *value = strtod(parser->current_token.lexeme, NULL);

    advance(parser);

    return !parser->had_error;
}

/* Parse YES or NO */
static int expect_boolean(Parser *parser, int *value)
{
    if (parser->current_token.type == TOK_YES) {
        *value = 1;
        advance(parser);
        return !parser->had_error;
    }

    if (parser->current_token.type == TOK_NO) {
        *value = 0;
        advance(parser);
        return !parser->had_error;
    }

    fprintf(stderr,
            "Parser error at line %d, column %d: "
            "Expected YES or NO.\n",
            parser->current_token.line,
            parser->current_token.column);

    parser->had_error = 1;
    return 0;
}

/* =========================================
   3. ZONE PARSING
   ========================================= */

/* Parse one ZONE declaration */
static int parse_zone(Parser *parser, ProgramNode *program)
{
    ZoneNode zone = {0};

    /* ZONE */
    if (!consume(parser, TOK_ZONE, "Expected ZONE.")) {
        return 0;
    }

    /* Zone name */
    if (parser->current_token.type != TOK_STRING) {
        fprintf(stderr, "Expected zone name.\n");
        parser->had_error = 1;
        goto failure;
    }

    zone.name = copy_lexeme(parser->current_token);

    if (zone.name == NULL) {
        parser->had_error = 1;
        goto failure;
    }

    advance(parser);

    /* Opening brace */
    if (!consume(parser, TOK_LBRACE, "Expected '{'.")) {
        goto failure;
    }

    /* HEAT */
    if (!consume(parser, TOK_HEAT, "Expected HEAT.")) {
        goto failure;
    }

    if (!expect_number(parser, &zone.heat,
                       "Expected heat value.")) {
        goto failure;
    }

    if (!consume(parser, TOK_SEMICOLON,
                 "Expected ';' after HEAT.")) {
        goto failure;
    }

    /* SHADE */
    if (!consume(parser, TOK_SHADE, "Expected SHADE.")) {
        goto failure;
    }

    if (!expect_number(parser, &zone.shade,
                       "Expected shade value.")) {
        goto failure;
    }

    if (!consume(parser, TOK_SEMICOLON,
                 "Expected ';' after SHADE.")) {
        goto failure;
    }

    /* WATER */
    if (!consume(parser, TOK_WATER, "Expected WATER.")) {
        goto failure;
    }

    if (!expect_boolean(parser, &zone.water_available)) {
        goto failure;
    }

    if (!consume(parser, TOK_SEMICOLON,
                 "Expected ';' after WATER.")) {
        goto failure;
    }

    /* Closing brace */
    if (!consume(parser, TOK_RBRACE, "Expected '}'.")) {
        goto failure;
    }

    /* Add zone to AST */
    ZoneNode *new_zones = realloc(
        program->zones,
        (program->zone_count + 1) * sizeof(ZoneNode)
    );

    if (new_zones == NULL) {
        fprintf(stderr, "Memory allocation failed.\n");
        parser->had_error = 1;
        goto failure;
    }

    program->zones = new_zones;

    program->zones[program->zone_count] = zone;
    program->zone_count++;

    return 1;

failure:
    free(zone.name);
    return 0;
}

/* =========================================
   4. ROUTE PARSING
   ========================================= */

/* Parse one ROUTE declaration */
static int parse_route(Parser *parser, ProgramNode *program)
{
    RouteNode route = {0};

    /* ROUTE */
    if (!consume(parser, TOK_ROUTE, "Expected ROUTE.")) {
        return 0;
    }

    /* Route name */
    if (parser->current_token.type != TOK_STRING) {
        fprintf(stderr, "Expected route name.\n");
        parser->had_error = 1;
        goto failure;
    }

    route.name = copy_lexeme(parser->current_token);

    if (route.name == NULL) {
        parser->had_error = 1;
        goto failure;
    }

    advance(parser);

    /* VIA */
    if (!consume(parser, TOK_VIA, "Expected VIA.")) {
        goto failure;
    }

    /* Opening parenthesis */
    if (!consume(parser, TOK_LPAREN, "Expected '('.")) {
        goto failure;
    }

    /* Read zone names */
    while (parser->current_token.type == TOK_STRING &&
           !parser->had_error) {

        char *zone_name = copy_lexeme(parser->current_token);

        if (zone_name == NULL) {
            parser->had_error = 1;
            goto failure;
        }

        char **new_names = realloc(
            route.zone_names,
            (route.zone_count + 1) * sizeof(char *)
        );

        if (new_names == NULL) {
            free(zone_name);
            fprintf(stderr, "Memory allocation failed.\n");
            parser->had_error = 1;
            goto failure;
        }

        route.zone_names = new_names;

        route.zone_names[route.zone_count] = zone_name;
        route.zone_count++;

        advance(parser);

        if (parser->current_token.type == TOK_COMMA) {
            advance(parser);
        } else {
            break;
        }
    }

    /* At least two zones required */
    if (route.zone_count < 2) {
        fprintf(stderr,
                "Parser error: A route must contain "
                "at least two zones.\n");

        parser->had_error = 1;
        goto failure;
    }

    /* Closing parenthesis */
    if (!consume(parser, TOK_RPAREN, "Expected ')'.")) {
        goto failure;
    }

    /* Semicolon */
    if (!consume(parser, TOK_SEMICOLON,
                 "Expected ';' after ROUTE.")) {
        goto failure;
    }

    /* Add route to AST */
    RouteNode *new_routes = realloc(
        program->routes,
        (program->route_count + 1) * sizeof(RouteNode)
    );

    if (new_routes == NULL) {
        fprintf(stderr, "Memory allocation failed.\n");
        parser->had_error = 1;
        goto failure;
    }

    program->routes = new_routes;

    program->routes[program->route_count] = route;
    program->route_count++;

    return 1;

failure:
    free(route.name);

    for (size_t i = 0; i < route.zone_count; i++) {
        free(route.zone_names[i]);
    }

    free(route.zone_names);

    return 0;
}

/* =========================================
   5. MAIN PROGRAM PARSER
   ========================================= */

ProgramNode *parser_parse(Parser *parser)
{
    ProgramNode *program = ast_create_program();

    if (program == NULL) {
        fprintf(stderr, "Memory allocation failed.\n");
        parser->had_error = 1;
        return NULL;
    }

    /* THERMOPATH "ProgramName"; */
    if (!consume(parser, TOK_THERMOPATH,
                 "Expected THERMOPATH.")) {
        goto failure;
    }

    if (parser->current_token.type != TOK_STRING) {
        fprintf(stderr, "Expected program name.\n");
        parser->had_error = 1;
        goto failure;
    }

    program->program_name = copy_lexeme(parser->current_token);

    if (program->program_name == NULL) {
        parser->had_error = 1;
        goto failure;
    }

    advance(parser);

    if (!consume(parser, TOK_SEMICOLON,
                 "Expected ';' after program name.")) {
        goto failure;
    }

    /* CITY "CityName"; */
    if (!consume(parser, TOK_CITY,
                 "Expected CITY declaration.")) {
        goto failure;
    }

    if (parser->current_token.type != TOK_STRING) {
        fprintf(stderr, "Expected city name.\n");
        parser->had_error = 1;
        goto failure;
    }

    program->city_name = copy_lexeme(parser->current_token);

    if (program->city_name == NULL) {
        parser->had_error = 1;
        goto failure;
    }

    advance(parser);

    if (!consume(parser, TOK_SEMICOLON,
                 "Expected ';' after city name.")) {
        goto failure;
    }

    /* Parse all ZONE declarations */
    while (parser->current_token.type == TOK_ZONE &&
           !parser->had_error) {

        if (!parse_zone(parser, program)) {
            goto failure;
        }
    }

    /* Parse all ROUTE declarations */
    while (parser->current_token.type == TOK_ROUTE &&
           !parser->had_error) {

        if (!parse_route(parser, program)) {
            goto failure;
        }
    }

    if (parser->had_error) {
        goto failure;
    }

    /* =====================================
       6. DISPLAY PARSED AST
       ===================================== */

    printf("\n========== THERMOPATH PARSER ==========\n");

    printf("Program: %s\n", program->program_name);
    printf("City: %s\n", program->city_name);

    /* Display zones */
    printf("\nTotal Zones: %zu\n", program->zone_count);

    for (size_t i = 0; i < program->zone_count; i++) {

        printf("\nZone: %s\n",
               program->zones[i].name);

        printf("Heat: %.2f\n",
               program->zones[i].heat);

        printf("Shade: %.2f\n",
               program->zones[i].shade);

        printf("Water: %s\n",
               program->zones[i].water_available
                   ? "YES" : "NO");
    }

    /* Display routes */
    printf("\nTotal Routes: %zu\n", program->route_count);

    for (size_t i = 0; i < program->route_count; i++) {

        printf("\nRoute: %s\n",
               program->routes[i].name);

        printf("Via: ");

        for (size_t j = 0;
             j < program->routes[i].zone_count;
             j++) {

            printf("%s",
                   program->routes[i].zone_names[j]);

            if (j + 1 < program->routes[i].zone_count) {
                printf(" -> ");
            }
        }

        printf("\n");
    }

    printf("\nParser completed successfully.\n");

    return program;

failure:
    ast_free_program(program);
    return NULL;
}
