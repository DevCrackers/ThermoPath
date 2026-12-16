# ThermoPath

**A C11-Based Domain-Specific Language Compiler for Heat-Aware Pedestrian Route Evaluation**

ThermoPath is a web-based compiler for a custom domain-specific language (DSL). You use the
language to describe city zones, pedestrian routes and walking policies. The compiler then checks
each route against heat, shade and water-availability requirements and recommends the most
comfortable one.

---

## Table of Contents

1. [Introduction](#1-introduction)
2. [Main Objectives](#2-main-objectives)
3. [Core Features](#3-core-features)
4. [Example Program](#4-example-program)
5. [Language Reference](#5-language-reference)
6. [Compiler Architecture](#6-compiler-architecture)
7. [Route Evaluation](#7-route-evaluation)
8. [Technology Stack](#8-technology-stack)
9. [Project Structure](#9-project-structure)
10. [Getting Started](#10-getting-started)
11. [Expected Outcome](#11-expected-outcome)

---

## 1. Introduction

In urban areas, pedestrians often face excessive heat when walking through streets with limited
shade and little access to drinking water. Most route planners optimise for distance and travel
time and ignore environmental comfort.

ThermoPath addresses this with a purpose-built programming language. A ThermoPath program defines
environmental **zones**, pedestrian **routes** through those zones, and walking **policies**. The
compiler processes the program, validates its syntax and semantics, generates intermediate code and
runs that code to evaluate each route against the chosen policy.

The compiler is written entirely in **C11**. The web interface uses HTML, CSS and JavaScript, and a
small **Node.js** server connects the browser to the compiler.

## 2. Main Objectives

- Design and implement an original domain-specific programming language.
- Develop a hand-written lexical analyser and syntax analyser in C11.
- Construct an Abstract Syntax Tree (AST).
- Implement symbol table management and semantic analysis.
- Generate Three-Address Code (TAC) as the intermediate representation.
- Develop a route evaluation engine that executes the TAC.
- Identify routes that violate user-defined environmental policies.
- Recommend suitable pedestrian routes based on environmental conditions.
- Provide an interactive web-based compiler interface.

## 3. Core Features

| Feature              | Description                                                          |
| -------------------- | -------------------------------------------------------------------- |
| Zone Definition      | Define environmental conditions for different city areas.            |
| Route Definition     | Create pedestrian routes connecting multiple zones.                  |
| Policy Configuration | Set maximum heat, minimum shade and water-availability requirements. |
| Lexical Analysis     | Convert source code into tokens.                                     |
| Syntax Analysis      | Validate the program against the language grammar.                   |
| Semantic Analysis    | Detect undeclared zones, duplicate declarations and invalid values.  |
| Intermediate Code    | Generate Three-Address Code.                                         |
| Route Evaluation     | Calculate route scores and check policy violations.                  |
| Route Recommendation | Identify the most suitable route among the valid alternatives.       |

## 4. Example Program

```
THERMOPATH "CampusPlan";

CITY "GreenCity";

ZONE "Campus" {
    HEAT 38;
    SHADE 70;
    WATER YES;
}

ZONE "Market" {
    HEAT 42;
    SHADE 15;
    WATER NO;
}

ZONE "Park" {
    HEAT 32;
    SHADE 85;
    WATER YES;
}

ROUTE "RouteA" VIA ("Campus", "Park");
ROUTE "RouteB" VIA ("Campus", "Market");

POLICY "SafeWalking" {
    MAX_HEAT 40;
    MIN_SHADE 50;
    REQUIRE_WATER YES;
}

EVALUATE ALL_ROUTES USING "SafeWalking";
```

> The environmental values are fictional sample data for demonstrating the compiler.

Expected result: `RouteA` passes every rule and is recommended (score 81.25). `RouteB` breaks all
three rules in the `Market` zone (heat 42 > 40, shade 15 < 50, no water).

[`examples/basic.thp`](examples/basic.thp) is this program, and
[`examples/errors.thp`](examples/errors.thp) contains semantic errors on purpose.

## 5. Language Reference

### 5.1 Lexical elements

| Element     | Form                                                                    |
| ----------- | ----------------------------------------------------------------------- |
| Keywords    | `THERMOPATH CITY ZONE ROUTE VIA POLICY EVALUATE USING ALL_ROUTES`       |
|             | `HEAT SHADE WATER MAX_HEAT MIN_SHADE REQUIRE_WATER YES NO`              |
| Strings     | `"..."` on a single line, at most 255 characters (all names)             |
| Numbers     | Integer or decimal: `38`, `27.5`                                         |
| Punctuation | `;`  `,`  `{`  `}`  `(`  `)`                                             |
| Comments    | `// to end of line`                                                      |

Keywords are case-sensitive and written in upper case.

### 5.2 Grammar (EBNF)

```ebnf
program      = header , city , { zone } , { route } , policy , evaluate , EOF ;
header       = "THERMOPATH" , STRING , ";" ;
city         = "CITY" , STRING , ";" ;

zone         = "ZONE" , STRING , "{" ,
                 "HEAT" , NUMBER , ";" ,
                 "SHADE" , NUMBER , ";" ,
                 "WATER" , bool , ";" ,
               "}" ;

route        = "ROUTE" , STRING , "VIA" , "(" , STRING , "," , STRING ,
               { "," , STRING } , ")" , ";" ;

policy       = "POLICY" , STRING , "{" ,
                 "MAX_HEAT" , NUMBER , ";" ,
                 "MIN_SHADE" , NUMBER , ";" ,
                 "REQUIRE_WATER" , bool , ";" ,
               "}" ;

evaluate     = "EVALUATE" , "ALL_ROUTES" , "USING" , STRING , ";" ;
bool         = "YES" | "NO" ;
```

Zones come first, then routes, then exactly one policy and one `EVALUATE` statement. Properties
inside a zone or policy must appear in the order shown.

### 5.3 Semantic rules

| Rule                                                        | Severity |
| ----------------------------------------------------------- | -------- |
| At least one zone must be declared                          | Error    |
| Zone names and route names must be unique                   | Error    |
| `HEAT` and `MAX_HEAT` must not be negative                  | Error    |
| `SHADE` and `MIN_SHADE` must be between 0 and 100           | Error    |
| A route may only use declared zones                         | Error    |
| `EVALUATE ALL_ROUTES` needs at least one route              | Error    |
| `EVALUATE` must name the declared policy                    | Error    |
| A zone is declared but never used by a route                | Warning  |

A route with fewer than two zones is rejected by the parser.

## 6. Compiler Architecture

ThermoPath follows a traditional compiler pipeline. Each stage feeds the next, and the web
interface shows the output of every stage.

```
 source ──► Lexer ──► Parser ──► AST ──► Semantic ──► TAC ──► Execution ──► JSON report
            tokens    syntax            analysis +    gen.    engine (VM)
                      check             symbol table
```

1. **Lexical Analysis** – turns characters into tokens (keywords, identifiers, literals, operators),
   tracking line and column for every token.
2. **Syntax Analysis** – a hand-written recursive-descent parser checks the grammar and stops at
   the first syntax error.
3. **AST Construction** – the parser builds a tree of program, zone, route, policy and evaluate
   nodes.
4. **Semantic Analysis** – fills the symbol table and checks the rules in
   [5.3](#53-semantic-rules).
5. **Intermediate Code Generation** – lowers the `EVALUATE` statement into Three-Address Code.
6. **Execution Engine** – a small virtual machine runs the TAC, records violations and scores, and
   picks a recommended route.

See [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) for the source files and the TAC instructions.

Later stages only run when the earlier ones finished without errors.

## 7. Route Evaluation

For each route, every zone on the route is checked against the policy:

| Policy rule         | Violation when             |
| ------------------- | -------------------------- |
| `MAX_HEAT h`        | zone `HEAT` > `h`          |
| `MIN_SHADE s`       | zone `SHADE` < `s`         |
| `REQUIRE_WATER YES` | zone has `WATER NO`        |

Each zone also gets a comfort score:

```
zone_score  = 0.5 × SHADE + 20 × WATER + 1.5 × (50 − HEAT)      (WATER is 1 for YES, 0 for NO)
route_score = average zone_score over the zones on the route
```

A route is **valid** when it has no violations. The recommended route is the valid route with the
highest score. If no route is valid, nothing is recommended and the report names the route with the
fewest violations instead.

## 8. Technology Stack

| Component                   | Technology                     |
| --------------------------- | ------------------------------ |
| Compiler development        | C11                            |
| Frontend                    | HTML5, CSS3, JavaScript        |
| Backend communication       | Node.js (no external packages) |
| Compiler construction       | Hand-written lexer and parser  |
| Intermediate representation | Three-Address Code             |
| Build system                | GCC and Makefile               |
| Data exchange               | JSON (server ↔ browser)        |
| Version control             | Git and GitHub                 |

## 9. Project Structure

```
ThermoPath/
├── compiler/            C11 compiler
│   ├── include/         header files
│   ├── src/             lexer, parser, AST, semantic analysis, TAC, engine, main
│   ├── tests/           lexer and parser tests
│   └── Makefile
├── server/              Node.js server (serves the web UI, runs the compiler)
├── frontend/            web interface (HTML, CSS, JavaScript)
├── examples/            sample ThermoPath programs (.thp)
├── docs/                grammar, language spec, architecture
└── Makefile             shortcuts: make, make test, make run
```

## 10. Getting Started

### Requirements

- GCC (any version with C11 support) and `make`
- Node.js 18 or later

### Build and test

```sh
make          # builds compiler/build/thermopath
make test     # runs the tests
```

### Use the compiler from the command line

```sh
./compiler/build/thermopath examples/basic.thp     # prints every compiler stage
./compiler/build/thermopath -                      # read the program from stdin
```

Exit code `0` means the program compiled and ran, `1` means it has errors, and `2` means a usage or
file error. Errors and warnings are printed to stderr.

### Run the web interface

```sh
make run      # builds the compiler, then open http://localhost:3000
```

Set `PORT` to use a different port.

## 11. Expected Outcome

A working web-based compiler where users write programs in the ThermoPath language and watch the
whole compilation process. The interface shows the generated tokens, the AST, the symbol table,
semantic errors, the intermediate code and the route evaluation results.

ThermoPath shows how a custom domain-specific language can be designed and implemented to address
an overlooked urban problem through compiler construction and algorithmic route evaluation.
