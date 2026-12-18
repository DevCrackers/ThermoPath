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
7. [How the Code Works, Step by Step](#7-how-the-code-works-step-by-step)
8. [Route Evaluation](#8-route-evaluation)
9. [Example Programs and How to Run Them](#9-example-programs-and-how-to-run-them)
10. [Technology Stack](#10-technology-stack)
11. [Project Structure](#11-project-structure)
12. [Getting Started](#12-getting-started)
13. [Expected Outcome](#13-expected-outcome)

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
THERMOPATH "CampusRoute";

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

This program is [`examples/basic.thp`](examples/basic.thp). Six more examples are described in
[section 9](#9-example-programs-and-how-to-run-them).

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

There are 17 keywords. They are case-sensitive and written in upper case.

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
 source ──► Lexer ──► Parser ──► AST ──► Semantic ──► TAC ──► Execution ──► report
            tokens    syntax            analysis +    gen.    engine (VM)
                      check             symbol table
```

| Stage                        | Source file                    | Output                        |
| ---------------------------- | ------------------------------ | ----------------------------- |
| 1. Lexical analysis          | `lexer.c`, `token.c`           | tokens with line and column   |
| 2. Syntax analysis           | `parser.c`                     | yes/no: does the grammar fit? |
| 3. AST construction          | `parser.c`, `ast.c`            | `ProgramNode` tree            |
| 4. Semantic analysis         | `semantic.c`                   | symbol table, errors          |
| 5. Intermediate code         | `tac.c`                        | Three-Address Code            |
| 6. Execution engine          | `engine.c`                     | scores, violations, route     |
| Driver                       | `main.c`                       | runs the stages in order      |

A later stage only runs when the earlier ones finished without errors. See
[`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) for the TAC instruction list.

## 7. How the Code Works, Step by Step

This section follows `examples/basic.thp` through the compiler. Every output shown here is the real
output of `./compiler/build/thermopath examples/basic.thp`.

### Step 0: `main.c` reads the program and runs the stages

`main()` takes one argument: a file name, or `-` to read from standard input. `read_source()`
loads the whole file into one string. `main()` then calls each stage in order and prints its result
under a header such as `========== TOKENS ==========`. If a stage fails, `main()` prints
`Compilation stopped: ...` and exits with status `1`. The web interface uses the same headers to
split the output into tabs.

### Step 1: Lexical analysis (`lexer.c`, `token.c`)

The lexer turns the characters into **tokens**. Its state is the `Lexer` struct: the source
string, the current `position`, and the current `line` and `column`.

Each call to `lexer_next()` returns one `Token` (type, text, line, column):

1. Skip spaces, tabs and new lines, and skip `//` comments to the end of the line.
2. Look at the next character and decide what kind of token starts there:

   | First character   | What the lexer does                                                      |
   | ----------------- | ------------------------------------------------------------------------ |
   | letter or `_`     | Read the whole word. `keyword_type()` looks it up in the 17 keywords; any other word is an `IDENTIFIER`. |
   | digit             | Read digits, and a `.` with more digits for a decimal: a `NUMBER`.       |
   | `"`               | Read up to the closing `"`: a `STRING`. A new line first is an error (`UNTERMINATED_STRING`). |
   | `{ } ( ) , ;`     | The matching punctuation token.                                          |
   | anything else     | A `TOK_ERROR` token, for example for `%` or `@`.                         |
   | end of text       | `EOF`.                                                                   |

For the line `    HEAT 38;` (line 7) the lexer produces:

```
HEAT           HEAT                 7:5
NUMBER         38                   7:10
SEMICOLON      ;                    7:12
```

`basic.thp` gives 82 tokens, including the final `EOF`.

### Step 2: Syntax analysis (`parser.c`)

The parser is a hand-written **recursive-descent** parser: one C function for each grammar rule
(`parse_zone`, `parse_route`, `parse_policy`, `parse_evaluate`). It asks the lexer for one token at
a time and keeps the current one in `parser->current_token`.

The key helper is `consume(parser, expected, message)`:

- If the current token has the expected type, move on to the next token.
- If not, print `Parser error at line L, column C: message` and stop.

`parser_parse()` follows the grammar from top to bottom:

```
THERMOPATH "name" ;   →   CITY "name" ;   →   while ZONE:  parse_zone()
                      →   while ROUTE: parse_route()   →   parse_policy()
                      →   parse_evaluate()             →   EOF
```

For example, `parse_zone()` expects exactly
`ZONE STRING { HEAT NUMBER ; SHADE NUMBER ; WATER YES|NO ; }`. If the `;` after `HEAT 38` is
missing, the parser reports it and stops:

```
Parser error at line 8, column 5: Expected ';' after HEAT.
Compilation stopped: syntax errors.
```

Lexical errors surface here too: when the parser receives a `TOK_ERROR` token it prints
`Lexical error at line L, column C: ...`. The parser stops at the **first** error and frees the
partly built tree.

### Step 3: The Abstract Syntax Tree (`ast.h`, `ast.c`)

While parsing, each declaration is stored in a C struct. Together they form the AST:

| Struct        | Holds                                                         |
| ------------- | ------------------------------------------------------------- |
| `ProgramNode` | program name, city name, all zones, all routes, the policy, and the policy named by `EVALUATE` |
| `ZoneNode`    | `name`, `heat`, `shade`, `water_available` (1 or 0)           |
| `RouteNode`   | `name`, the list of `zone_names`, `zone_count`                |
| `PolicyNode`  | `name`, `max_heat`, `min_shade`, `require_water`              |

`ast_print()` prints the tree:

```
Program "CampusRoute"
|-- City "GreenCity"
|-- Zone "Campus"  heat=38.0  shade=70.0  water=YES
|-- Zone "Market"  heat=42.0  shade=15.0  water=NO
|-- Zone "Park"  heat=32.0  shade=85.0  water=YES
|-- Route "RouteA"  via Campus -> Park
|-- Route "RouteB"  via Campus -> Market
|-- Policy "SafeWalking"  max_heat=40.0  min_shade=50.0  require_water=YES
`-- Evaluate ALL_ROUTES using "SafeWalking"
```

At this point, names in routes are just text: nothing has checked yet that `"Park"` is a real zone.

### Step 4: Semantic analysis (`semantic.c`)

The parser only checks the *shape* of the program. Semantic analysis checks its *meaning*, using a
**symbol table**: an array of up to 256 entries, each with a `name`, a `kind` (zone, route or
policy) and a `used` flag.

- `declare()` adds a name, and reports an error if that name already exists for the same kind.
- `lookup()` finds a name of a given kind, or returns `NULL`.

`semantic_analyze()` works in this order:

1. **Zones:** declare each zone; check `HEAT ≥ 0` and `0 ≤ SHADE ≤ 100`.
2. **Routes:** declare each route; `lookup()` every zone it passes through. An unknown zone is an
   error; a known zone is marked `used`.
3. **Policy:** declare it; check `MAX_HEAT ≥ 0` and `0 ≤ MIN_SHADE ≤ 100`.
4. **EVALUATE:** the policy name must be in the symbol table.
5. **Warnings:** every zone that is still not `used`.

Unlike the parser, semantic analysis reports **every** problem before stopping. For
`examples/errors.thp`:

```
Semantic error: zone "Campus" has SHADE 120.0, must be between 0 and 100.
Semantic error: ZONE "Campus" is declared more than once.
Semantic error: route "RouteA" uses undeclared zone "Library".
Semantic error: EVALUATE uses undeclared policy "FastWalking".
Warning: zone "Lake" is never used by a route.
Compilation stopped: 4 semantic error(s).
```

### Step 5: Three-Address Code generation (`tac.c`)

Now the program is known to be correct, `tac_generate()` turns the `EVALUATE` statement into
**Three-Address Code**: simple instructions with at most one result (`tN`, a *temporary*) and two
operands (a temporary or a constant).

For each route it emits:

1. `route_begin "R"` and `t0 = 0` (the running score).
2. For each zone on the route, `gen_zone()` emits:
   - three `load`s for the zone's heat, shade and water,
   - the policy checks: `if heat > MAX_HEAT`, `if shade < MIN_SHADE`, and
     `if water < 1` (only when `REQUIRE_WATER YES`). The policy limits are written in as constants,
   - six arithmetic instructions for the zone's comfort score, which is then added to `t0`.
3. `route_end "R" score = t0 / <number of zones>`.

The code for the first zone of `RouteA`:

```
  0: route_begin "RouteA"
  1:     t0 = 0
  2:     t1 = load Campus.heat
  3:     t2 = load Campus.shade
  4:     t3 = load Campus.water
  5:     if t1 > 40 violate MAX_HEAT at Campus
  6:     if t2 < 50 violate MIN_SHADE at Campus
  7:     if t3 < 1 violate REQUIRE_WATER at Campus
  8:     t4 = t2 * 0.5
  9:     t5 = t3 * 20
 10:     t6 = 50 - t1
 11:     t7 = t6 * 1.5
 12:     t8 = t4 + t5
 13:     t9 = t8 + t7
 14:     t0 = t0 + t9
         ... the same for zone Park ...
 28: route_end "RouteA" score = t0 / 2
```

### Step 6: The execution engine (`engine.c`)

The engine is a small **virtual machine** that runs the TAC. Its memory is an array of numbers, one
per temporary (`temps[0]`, `temps[1]`, ...).

`engine_run()` goes through the instructions one by one:

| Instruction         | What the engine does                                                  |
| ------------------- | --------------------------------------------------------------------- |
| `route_begin`       | Start a new result row for this route.                                |
| `t = constant`      | Store the value in the temporary.                                     |
| `load Zone.field`   | Find the zone in the AST and read its heat, shade or water (YES = 1). |
| `+`, `-`, `*`       | Calculate and store the result.                                       |
| `if a > b violate`  | If the condition is true, record a violation (route, zone, rule, value, limit). |
| `route_end`         | Route score = running total ÷ number of zones.                        |

After the last instruction, the engine picks the result:

- **Recommended route:** the route with **no** violations and the **highest** score.
- If no route is valid: the route with the **fewest** violations is named instead.

`engine_print_report()` prints the final report:

```
ROUTE            SCORE    VIOLATIONS STATUS
RouteA           81.25    0          VALID
RouteB           46.25    3          INVALID

Violations:
  RouteB: zone Market breaks MAX_HEAT (value 42, limit 40)
  RouteB: zone Market breaks MIN_SHADE (value 15, limit 50)
  RouteB: zone Market breaks REQUIRE_WATER (value 0, limit 1)

Recommended route: RouteA
```

### Step 7: The web interface (`server/server.js`, `frontend/`)

1. When the page opens, `app.js` calls `GET /examples` to fill the **Example** dropdown, then loads
   the first example with `GET /example?name=basic` and compiles it.
2. **Compile & Run** (or **Ctrl+Enter**) sends the editor text to `POST /compile`.
3. `server.js` starts `compiler/build/thermopath -`, writes the program to its standard input, and
   stops it if it runs longer than 5 seconds.
4. The server returns `{ exitCode, stdout, stderr }` as JSON.
5. `app.js` splits `stdout` at the `==========` headers into tabs (Tokens, AST, Symbol Table,
   Three-Address Code, Evaluation), shows `stderr` (errors and warnings) in a red box, and shows
   **Success** or **Errors found**.

## 8. Route Evaluation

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

Worked example for `RouteA` (Campus → Park):

```
Campus: 0.5 × 70 + 20 × 1 + 1.5 × (50 − 38) = 35 + 20 + 18   = 73
Park:   0.5 × 85 + 20 × 1 + 1.5 × (50 − 32) = 42.5 + 20 + 27 = 89.5
RouteA: (73 + 89.5) / 2 = 81.25
```

A route is **valid** when it has no violations. The recommended route is the valid route with the
highest score. If no route is valid, nothing is recommended and the report names the route with the
fewest violations instead.

## 9. Example Programs and How to Run Them

The [`examples/`](examples/) folder has seven programs. Each one shows a different part of the
compiler:

| Example                | What it shows                                                    | Result                                        |
| ---------------------- | ---------------------------------------------------------------- | --------------------------------------------- |
| `basic.thp`            | The program from the project overview                            | RouteA recommended (81.25)                    |
| `downtown.thp`         | Six zones, routes through three or four zones, decimal values    | Riverside recommended (70.44)                 |
| `evening_stroll.thp`   | `REQUIRE_WATER NO`: zones without water can still pass           | ViaGarden recommended (60.25)                 |
| `heatwave.thp`         | A strict policy that no route can meet                           | No valid route; RiverPath has fewest violations |
| `errors.thp`           | Semantic errors on purpose                                       | 4 semantic errors, 1 warning                  |
| `syntax_error.thp`     | A missing `;`                                                    | Parser error at line 8                        |
| `lexical_error.thp`    | `SHADE 70%;` with a character the language does not have         | Lexical error at line 8, column 13            |

### Option 1: In the web interface

Start the server with `make run` and open <http://localhost:3000>. Pick a program from the
**Example** dropdown: it loads into the editor and compiles straight away, and the line under the
toolbar says what it demonstrates. You can then edit it and press **Compile & Run**.

### Option 2: With `make`

```sh
make list-examples                 # show every example and what it demonstrates
make example                       # run basic.thp
make example NAME=downtown         # run any example by name
make examples                      # run all examples, one after another (short output)
```

### Option 3: With the compiler directly

```sh
./compiler/build/thermopath examples/heatwave.thp          # every stage of one example
./compiler/build/thermopath examples/heatwave.thp 2>/dev/null | sed -n '/EVALUATION/,$p'
                                                           # only the evaluation result
cat examples/downtown.thp | ./compiler/build/thermopath -  # read the program from stdin
```

### Adding your own example

Save a `.thp` file in `examples/`. Put a one-line description on the first line as a comment, for
example `// Rainy day: all zones have water.`. The new program then shows up automatically in the
web dropdown and in `make list-examples`, and runs with `make example NAME=<file name>`.

## 10. Technology Stack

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

## 11. Project Structure

```
ThermoPath/
├── compiler/
│   ├── include/         header files (token.h, lexer.h, ast.h, parser.h, semantic.h, tac.h, engine.h)
│   ├── src/             token.c, lexer.c, parser.c, ast.c, semantic.c, tac.c, engine.c, main.c
│   ├── tests/           lexer and parser tests
│   └── Makefile         builds compiler/build/thermopath and runs the tests
├── server/server.js     Node.js server: serves the web UI, lists examples, runs the compiler
├── frontend/            web interface: index.html, css/style.css, js/app.js
├── examples/            seven sample programs (.thp)
├── docs/                grammar, language spec, architecture
└── Makefile             shortcuts: make, make test, make run, make example, make examples
```

## 12. Getting Started

### Requirements

- GCC (any version with C11 support) and `make`
- Node.js 18 or later (only for the web interface)

On Ubuntu: `sudo apt install build-essential`, and Node.js from <https://nodejs.org> or `nvm`.

### Build and test

```sh
make          # builds compiler/build/thermopath
make test     # lexer test, parser test, and every example's expected result
```

### Run the web interface

```sh
make run      # builds the compiler and starts the server
```

Open <http://localhost:3000>, choose an example or write your own program, and press
**Compile & Run**. Stop the server with **Ctrl+C**. To use another port:
`PORT=4000 make run`.

### Run from the command line

```sh
./compiler/build/thermopath examples/basic.thp     # prints every compiler stage
./compiler/build/thermopath -                      # read the program from stdin
```

Exit code `0` means the program compiled and ran, `1` means it has errors, and `2` means a usage or
file error. Errors and warnings are printed to stderr.

### Troubleshooting

| Problem                                   | Fix                                                   |
| ----------------------------------------- | ----------------------------------------------------- |
| `node: command not found`                 | Install Node.js, or run `nvm use` if you use nvm      |
| `gcc: not found`                          | `sudo apt install build-essential`                    |
| Port 3000 already in use                  | `PORT=4000 make run`                                  |
| "Compiler not built" in the browser       | Run `make`, then `make run`                           |

## 13. Expected Outcome

A working web-based compiler where users write programs in the ThermoPath language and watch the
whole compilation process. The interface shows the generated tokens, the AST, the symbol table,
semantic errors, the intermediate code and the route evaluation results.

ThermoPath shows how a custom domain-specific language can be designed and implemented to address
an overlooked urban problem through compiler construction and algorithmic route evaluation.
