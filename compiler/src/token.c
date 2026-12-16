
#include "token.h"

const char *token_type_name(TokenType type)
{
    static const char *names[TOK_COUNT] = {
        [TOK_EOF] = "EOF",
        [TOK_ERROR] = "ERROR",
        [TOK_IDENTIFIER] = "IDENTIFIER",
        [TOK_STRING] = "STRING",
        [TOK_NUMBER] = "NUMBER",
        [TOK_THERMOPATH] = "THERMOPATH",
        [TOK_CITY] = "CITY",
        [TOK_ZONE] = "ZONE",
        [TOK_HEAT] = "HEAT",
        [TOK_SHADE] = "SHADE",
        [TOK_WATER] = "WATER",
        [TOK_YES] = "YES",
        [TOK_NO] = "NO",
        [TOK_ROUTE] = "ROUTE",
        [TOK_VIA] = "VIA",
        [TOK_POLICY] = "POLICY",
        [TOK_MAX_HEAT] = "MAX_HEAT",
        [TOK_MIN_SHADE] = "MIN_SHADE",
        [TOK_REQUIRE_WATER] = "REQUIRE_WATER",
        [TOK_EVALUATE] = "EVALUATE",
        [TOK_ALL_ROUTES] = "ALL_ROUTES",
        [TOK_USING] = "USING",
        [TOK_LBRACE] = "LBRACE",
        [TOK_RBRACE] = "RBRACE",
        [TOK_LPAREN] = "LPAREN",
        [TOK_RPAREN] = "RPAREN",
        [TOK_COMMA] = "COMMA",
        [TOK_SEMICOLON] = "SEMICOLON"
    };

    if (type < TOK_EOF || type >= TOK_COUNT) {
        return "UNKNOWN";
    }

    return names[type];
}
