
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
   5. POLICY AND EVALUATE PARSING
   ========================================= */

/* Parse the POLICY declaration */
static int parse_policy(Parser *parser, ProgramNode *program)
{
    if (!consume(parser, TOK_POLICY, "Expected POLICY.")) {
        return 0;
    }

    if (parser->current_token.type != TOK_STRING) {
        fprintf(stderr,
                "Parser error at line %d, column %d: "
                "Expected policy name.\n",
                parser->current_token.line,
                parser->current_token.column);
        parser->had_error = 1;
        return 0;
    }

    program->policy.name = copy_lexeme(parser->current_token);

    if (program->policy.name == NULL) {
        parser->had_error = 1;
        return 0;
    }

    advance(parser);

    return consume(parser, TOK_LBRACE, "Expected '{'.")
        && consume(parser, TOK_MAX_HEAT, "Expected MAX_HEAT.")
        && expect_number(parser, &program->policy.max_heat,
                         "Expected MAX_HEAT value.")
        && consume(parser, TOK_SEMICOLON,
                   "Expected ';' after MAX_HEAT.")
        && consume(parser, TOK_MIN_SHADE, "Expected MIN_SHADE.")
        && expect_number(parser, &program->policy.min_shade,
                         "Expected MIN_SHADE value.")
        && consume(parser, TOK_SEMICOLON,
                   "Expected ';' after MIN_SHADE.")
        && consume(parser, TOK_REQUIRE_WATER, "Expected REQUIRE_WATER.")
        && expect_boolean(parser, &program->policy.require_water)
        && consume(parser, TOK_SEMICOLON,
                   "Expected ';' after REQUIRE_WATER.")
        && consume(parser, TOK_RBRACE, "Expected '}'.");
}

/* Parse the EVALUATE statement */
static int parse_evaluate(Parser *parser, ProgramNode *program)
{
    if (!consume(parser, TOK_EVALUATE, "Expected EVALUATE.") ||
        !consume(parser, TOK_ALL_ROUTES, "Expected ALL_ROUTES.") ||
        !consume(parser, TOK_USING, "Expected USING.")) {
        return 0;
    }

    if (parser->current_token.type != TOK_STRING) {
        fprintf(stderr,
                "Parser error at line %d, column %d: "
                "Expected policy name after USING.\n",
                parser->current_token.line,
                parser->current_token.column);
        parser->had_error = 1;
        return 0;
    }

    program->evaluation_policy = copy_lexeme(parser->current_token);

    if (program->evaluation_policy == NULL) {
        parser->had_error = 1;
        return 0;
    }

    advance(parser);

    return consume(parser, TOK_SEMICOLON,
                   "Expected ';' after EVALUATE statement.");
}

/* =========================================
   6. MAIN PROGRAM PARSER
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

    /* POLICY "Name" { ... } */
    if (!parse_policy(parser, program)) {
        goto failure;
    }

    /* EVALUATE ALL_ROUTES USING "Name"; */
    if (!parse_evaluate(parser, program)) {
        goto failure;
    }

    /* Nothing may follow the evaluation statement */
    if (!consume(parser, TOK_EOF,
                 "Expected end of file after EVALUATE statement.")) {
        goto failure;
    }

    return program;

failure:
    ast_free_program(program);
    return NULL;
}
