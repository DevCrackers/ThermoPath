
#ifndef TOKEN_H
#define TOKEN_H

#define TOKEN_LEXEME_MAX 256

typedef enum {
    /* Special tokens */
    TOK_EOF,
    TOK_ERROR,

    /* Literals */
    TOK_IDENTIFIER,
    TOK_STRING,
    TOK_NUMBER,

    /* Keywords */
    TOK_THERMOPATH,
    TOK_CITY,
    TOK_ZONE,
    TOK_HEAT,
    TOK_SHADE,
    TOK_WATER,
    TOK_YES,
    TOK_NO,
    TOK_ROUTE,
    TOK_VIA,
    TOK_POLICY,
    TOK_MAX_HEAT,
    TOK_MIN_SHADE,
    TOK_REQUIRE_WATER,
    TOK_EVALUATE,
    TOK_ALL_ROUTES,
    TOK_USING,

    /* Punctuation */
    TOK_LBRACE,
    TOK_RBRACE,
    TOK_LPAREN,
    TOK_RPAREN,
    TOK_COMMA,
    TOK_SEMICOLON,

    TOK_COUNT
} TokenType;

typedef struct {
    TokenType type;
    char lexeme[TOKEN_LEXEME_MAX];
    int line;
    int column;
} Token;

const char *token_type_name(TokenType type);

#endif
