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

ROUTE "RouteA" {
    Campus -> Park;
}

ROUTE "RouteB" {
    Campus -> Market;
}

POLICY "SafeWalking" {
    MAX_HEAT 40;
    MIN_SHADE 50;
    REQUIRE_WATER YES;
}

EVALUATE ALL_ROUTES USING "SafeWalking";
```

> The environmental values are fictional sample data for demonstrating the compiler.

Expected result: `RouteA` passes every rule and is recommended. `RouteB` breaks all three rules in
the `Market` zone (heat 42 > 40, shade 15 < 50, no water).

More programs, including ones that trigger errors on purpose, are in [`examples/`](examples/).

## 5. Language Reference

### 5.1 Lexical elements

| Element     | Form                                                                    |
| ----------- | ----------------------------------------------------------------------- |
| Keywords    | `THERMOPATH CITY ZONE ROUTE POLICY EVALUATE USING ALL_ROUTES`           |
|             | `HEAT SHADE WATER MAX_HEAT MIN_SHADE REQUIRE_WATER YES NO`              |
| Identifiers | `[A-Za-z_][A-Za-z0-9_]*` (used to refer to zones inside a route)        |
| Strings     | `"..."` on a single line (names of declarations)                         |
| Numbers     | Integer or decimal, optionally negative: `38`, `27.5`, `-4`              |
| Operators   | `->`  `;`  `,`  `{`  `}`                                                 |
| Comments    | `// to end of line` and `/* block */`                                    |

Keywords are case-sensitive and written in upper case.

### 5.2 Grammar (EBNF)

```ebnf
program      = header , [ city ] , { declaration } , { evaluate } ;
header       = "THERMOPATH" , STRING , ";" ;
city         = "CITY" , STRING , ";" ;
declaration  = zone | route | policy ;

zone         = "ZONE" , STRING , "{" , { zone_prop } , "}" ;
zone_prop    = "HEAT"  , NUMBER , ";"
             | "SHADE" , NUMBER , ";"
             | "WATER" , bool   , ";" ;

route        = "ROUTE" , STRING , "{" , path , ";" , "}" ;
path         = zone_ref , "->" , zone_ref , { "->" , zone_ref } ;
zone_ref     = IDENTIFIER | STRING ;

policy       = "POLICY" , STRING , "{" , { policy_rule } , "}" ;
policy_rule  = "MAX_HEAT"      , NUMBER , ";"
             | "MIN_SHADE"     , NUMBER , ";"
             | "REQUIRE_WATER" , bool   , ";" ;

evaluate     = "EVALUATE" , targets , "USING" , STRING , ";" ;
targets      = "ALL_ROUTES" | STRING , { "," , STRING } ;
bool         = "YES" | "NO" ;
```

### 5.3 Semantic rules

| Rule                                                               | Severity |
| ------------------------------------------------------------------ | -------- |
| A zone, route or policy name may be declared only once (per kind)  | Error    |
| A zone must define `HEAT`, `SHADE` and `WATER` exactly once        | Error    |
| `SHADE` and `MIN_SHADE` must be between 0 and 100                  | Error    |
| `HEAT` and `MAX_HEAT` must be between -50 and 60 (°C)              | Error    |
| A route may only reference declared zones                          | Error    |
| A policy rule may appear at most once in a policy                  | Error    |
| `EVALUATE` must name a declared policy and declared routes         | Error    |
| `EVALUATE ALL_ROUTES` needs at least one declared route            | Error    |
| A route visits the same zone twice in a row                        | Warning  |
| A zone is declared but never used by a route                       | Warning  |
| A policy has no rules                                              | Warning  |
| The program contains no `EVALUATE` statement                       | Warning  |

Declarations can appear in any order: the symbol table is built before any reference is checked.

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
2. **Syntax Analysis** – a hand-written recursive-descent parser checks the grammar and recovers
   from errors (panic mode) so that several errors can be reported in one run.
3. **AST Construction** – the parser builds a tree of program, zone, route, policy and evaluate
   nodes.
4. **Semantic Analysis** – fills the symbol table and checks the rules in
   [5.3](#53-semantic-rules).
5. **Intermediate Code Generation** – lowers every `EVALUATE` statement into Three-Address Code.
6. **Execution Engine** – a small virtual machine runs the TAC, records violations and scores, and
   picks a recommended route.

Later stages only run when the earlier ones finished without errors.

## 7. Route Evaluation

For each route in an `EVALUATE` statement, every zone on the route is checked against the policy:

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
| Data exchange               | JSON                           |
| Version control             | Git and GitHub                 |

## 9. Project Structure

```
ThermoPath/
├── compiler/            C11 compiler
│   ├── include/         header files
│   ├── src/             lexer, parser, AST, semantic analysis, TAC, engine, JSON output
│   ├── tests/           test runner
│   └── Makefile
├── server/              Node.js server (serves the web UI, runs the compiler)
├── public/              web interface (HTML, CSS, JavaScript)
├── examples/            sample ThermoPath programs (.tp)
└── README.md
```

## 10. Getting Started

### Requirements

- GCC (any version with C11 support) and `make`
- Node.js 18 or later

### Build the compiler

```sh
make -C compiler          # produces compiler/build/thermopath
make -C compiler test     # runs the test suite
```

### Use the compiler from the command line

```sh
./compiler/build/thermopath examples/campus.tp          # human-readable report
./compiler/build/thermopath --json examples/campus.tp   # JSON report (used by the web UI)
./compiler/build/thermopath -                           # read the program from stdin
```

Exit code `0` means the program compiled and ran, `1` means it has errors, and `2` means a usage or
file error.

### Run the web interface

```sh
make -C compiler
node server/server.js     # then open http://localhost:3000
```

Set `PORT` to use a different port.

## 11. Expected Outcome

A working web-based compiler where users write programs in the ThermoPath language and watch the
whole compilation process. The interface shows the generated tokens, the AST, the symbol table,
semantic errors, the intermediate code and the route evaluation results.

ThermoPath shows how a custom domain-specific language can be designed and implemented to address
an overlooked urban problem through compiler construction and algorithmic route evaluation.
