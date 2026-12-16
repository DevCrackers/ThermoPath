
#include <ctype.h>
#include <string.h>

#include "lexer.h"

static char peek(const Lexer *lexer)
{
    return lexer->source[lexer->position];
}

static char advance(Lexer *lexer)
{
    char c = lexer->source[lexer->position++];

    if (c == '\n') {
        lexer->line++;
        lexer->column = 1;
    } else {
        lexer->column++;
    }

    return c;
}

static Token make_token(TokenType type, const char *text,
                        int line, int column)
{
    Token token = {0};

    token.type = type;
    token.line = line;
    token.column = column;

    if (text != NULL) {
        strncpy(token.lexeme, text, TOKEN_LEXEME_MAX - 1);
        token.lexeme[TOKEN_LEXEME_MAX - 1] = '\0';
    }

    return token;
}

static void skip_whitespace(Lexer *lexer)
{
    while (isspace((unsigned char)peek(lexer))) {
        advance(lexer);
    }
}

static void skip_comment(Lexer *lexer)
{
    while (peek(lexer) != '\0' && peek(lexer) != '\n') {
        advance(lexer);
    }
}

static TokenType keyword_type(const char *word)
{
    static const struct {
        const char *word;
        TokenType type;
    } keywords[] = {
        {"THERMOPATH", TOK_THERMOPATH},
        {"CITY", TOK_CITY},
        {"ZONE", TOK_ZONE},
        {"HEAT", TOK_HEAT},
        {"SHADE", TOK_SHADE},
        {"WATER", TOK_WATER},
        {"YES", TOK_YES},
        {"NO", TOK_NO},
        {"ROUTE", TOK_ROUTE},
        {"VIA", TOK_VIA},
        {"POLICY", TOK_POLICY},
        {"MAX_HEAT", TOK_MAX_HEAT},
        {"MIN_SHADE", TOK_MIN_SHADE},
        {"REQUIRE_WATER", TOK_REQUIRE_WATER},
        {"EVALUATE", TOK_EVALUATE},
        {"ALL_ROUTES", TOK_ALL_ROUTES},
        {"USING", TOK_USING}
    };

    size_t count = sizeof(keywords) / sizeof(keywords[0]);

    for (size_t i = 0; i < count; i++) {
        if (strcmp(word, keywords[i].word) == 0) {
            return keywords[i].type;
        }
    }

    return TOK_IDENTIFIER;
}

void lexer_init(Lexer *lexer, const char *source)
{
    lexer->source = source;
    lexer->position = 0;
    lexer->line = 1;
    lexer->column = 1;
}

Token lexer_next(Lexer *lexer)
{
    char buffer[TOKEN_LEXEME_MAX];
    size_t length = 0;

    skip_whitespace(lexer);

    int start_line = lexer->line;
    int start_column = lexer->column;

    char c = peek(lexer);

    if (c == '\0') {
        return make_token(TOK_EOF, "EOF",
                          start_line, start_column);
    }

    /* Handle comments */
    if (c == '/') {
        advance(lexer);

        if (peek(lexer) == '/') {
            advance(lexer);
            skip_comment(lexer);
            return lexer_next(lexer);
        }

        return make_token(TOK_ERROR, "/",
                          start_line, start_column);
    }

    /* Identifiers and keywords */
    if (isalpha((unsigned char)c) || c == '_') {
        while (isalnum((unsigned char)peek(lexer)) ||
               peek(lexer) == '_') {

            if (length >= TOKEN_LEXEME_MAX - 1) {
                while (isalnum((unsigned char)peek(lexer)) ||
                       peek(lexer) == '_') {
                    advance(lexer);
                }

                return make_token(TOK_ERROR, "IDENTIFIER_TOO_LONG",
                                  start_line, start_column);
            }

            buffer[length++] = advance(lexer);
        }

        buffer[length] = '\0';

        return make_token(keyword_type(buffer), buffer,
                          start_line, start_column);
    }

    /* Numbers: integer or decimal */
    if (isdigit((unsigned char)c)) {
        while (isdigit((unsigned char)peek(lexer))) {
            if (length >= TOKEN_LEXEME_MAX - 1) {
                return make_token(TOK_ERROR, "NUMBER_TOO_LONG",
                                  start_line, start_column);
            }

            buffer[length++] = advance(lexer);
        }

        if (peek(lexer) == '.' &&
            isdigit((unsigned char)lexer->source[lexer->position + 1])) {

            buffer[length++] = advance(lexer);

            while (isdigit((unsigned char)peek(lexer))) {
                if (length >= TOKEN_LEXEME_MAX - 1) {
                    return make_token(TOK_ERROR, "NUMBER_TOO_LONG",
                                      start_line, start_column);
                }

                buffer[length++] = advance(lexer);
            }
        }

        buffer[length] = '\0';

        return make_token(TOK_NUMBER, buffer,
                          start_line, start_column);
    }

    /* Strings */
    if (c == '"') {
        advance(lexer);

        while (peek(lexer) != '"' && peek(lexer) != '\0') {
            if (peek(lexer) == '\n') {
                advance(lexer);
                return make_token(TOK_ERROR, "UNTERMINATED_STRING",
                                  start_line, start_column);
            }

            if (length >= TOKEN_LEXEME_MAX - 1) {
                return make_token(TOK_ERROR, "STRING_TOO_LONG",
                                  start_line, start_column);
            }

            buffer[length++] = advance(lexer);
        }

        if (peek(lexer) == '\0') {
            return make_token(TOK_ERROR, "UNTERMINATED_STRING",
                              start_line, start_column);
        }

        advance(lexer);
        buffer[length] = '\0';

        return make_token(TOK_STRING, buffer,
                          start_line, start_column);
    }

    /* Punctuation */
    advance(lexer);

    switch (c) {
        case '{':
            return make_token(TOK_LBRACE, "{",
                              start_line, start_column);

        case '}':
            return make_token(TOK_RBRACE, "}",
                              start_line, start_column);

        case '(':
            return make_token(TOK_LPAREN, "(",
                              start_line, start_column);

        case ')':
            return make_token(TOK_RPAREN, ")",
                              start_line, start_column);

        case ',':
            return make_token(TOK_COMMA, ",",
                              start_line, start_column);

        case ';':
            return make_token(TOK_SEMICOLON, ";",
                              start_line, start_column);

        default:
            buffer[0] = c;
            buffer[1] = '\0';

            return make_token(TOK_ERROR, buffer,
                              start_line, start_column);
    }
}
