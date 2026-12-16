
# ThermoPath Formal Grammar

## 1. Program Structure

program         = "THERMOPATH", STRING, ";",
                  "CITY", STRING, ";",
                  { zone_declaration },
                  { route_declaration },
                  policy_declaration,
                  evaluation_statement,
                  EOF ;

## 2. Zone Declaration

zone_declaration =
                  "ZONE", STRING, "{",
                  "HEAT", NUMBER, ";",
                  "SHADE", NUMBER, ";",
                  "WATER", BOOLEAN, ";",
                  "}" ;

## 3. Route Declaration

route_declaration =
                  "ROUTE", STRING, "VIA",
                  "(", STRING, { ",", STRING }, ")", ";" ;

## 4. Policy Declaration

policy_declaration =
                  "POLICY", STRING, "{",
                  "MAX_HEAT", NUMBER, ";",
                  "MIN_SHADE", NUMBER, ";",
                  "REQUIRE_WATER", BOOLEAN, ";",
                  "}" ;

## 5. Evaluation Statement

evaluation_statement =
                  "EVALUATE", "ALL_ROUTES",
                  "USING", STRING, ";" ;

## 6. Lexical Definitions

BOOLEAN         = "YES" | "NO" ;

STRING          = '"', { STRING_CHARACTER }, '"' ;

NUMBER          = DIGIT, { DIGIT },
                  [ ".", DIGIT, { DIGIT } ] ;

IDENTIFIER      = LETTER, { LETTER | DIGIT | "_" } ;

DIGIT           = "0" | "1" | "2" | "3" | "4"
                | "5" | "6" | "7" | "8" | "9" ;

LETTER          = "A" | "B" | ... | "Z"
                | "a" | "b" | ... | "z" ;

## 7. Comments and Whitespace

LINE_COMMENT    = "//", { any_character_except_newline } ;

WHITESPACE      = " " | "\t" | "\n" | "\r" ;

## 8. Semantic Constraints

1. A program must contain exactly one program declaration.
2. A program must contain exactly one city declaration.
3. At least one zone must be declared.
4. Zone names must be unique.
5. Route names must be unique.
6. Every route must reference declared zones.
7. Every route must contain at least two zones.
8. Heat values must be non-negative.
9. Shade values must be between 0 and 100.
10. A policy must contain valid constraints.
11. The evaluation statement must reference an existing policy.
12. The program must end with EOF after its evaluation statement.
