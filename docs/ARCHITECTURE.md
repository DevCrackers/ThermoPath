# ThermoPath Architecture

## Pipeline

```
source ─► lexer ─► parser ─► AST ─► semantic ─► TAC ─► engine ─► report
```

Each stage only runs if the previous one succeeded. `main.c` prints the output of every stage under
a `========== NAME ==========` header. The web UI uses these headers to split the output into tabs.

## Source files

| File                 | Stage                                                    |
| -------------------- | -------------------------------------------------------- |
| `token.c`, `lexer.c` | Lexical analysis: characters → tokens with line/column   |
| `parser.c`           | Recursive-descent parser, builds the AST                 |
| `ast.c`              | AST creation, printing and freeing                       |
| `semantic.c`         | Symbol table and semantic checks                         |
| `tac.c`              | Three-Address Code generation and printing               |
| `engine.c`           | Virtual machine that runs the TAC and picks a route      |
| `main.c`             | Command-line driver that runs all stages                 |

## Three-Address Code

Each instruction has at most one destination temporary (`tN`) and two operands, each a temporary or
a constant.

| Instruction                        | Meaning                                       |
| ---------------------------------- | --------------------------------------------- |
| `route_begin "R"`                  | start a new route result                      |
| `t1 = 0`                           | copy                                          |
| `t1 = load Zone.heat`              | read `heat`, `shade` or `water` (1/0) of a zone |
| `t3 = t1 + t2` / `-` / `*`         | arithmetic                                    |
| `if t1 > 40 violate MAX_HEAT at Z` | record a violation if the condition is true   |
| `route_end "R" score = t0 / 2`     | route score = sum of zone scores / zone count |

For every zone on a route, the generator emits three loads, the policy checks
(`REQUIRE_WATER` only if it is `YES`), and the score calculation:

```
zone_score = 0.5 * shade + 20 * water + 1.5 * (50 - heat)
```

## Web interface

`server/server.js` serves `frontend/` and handles `POST /compile`. It runs
`compiler/build/thermopath -` with the program text on stdin and returns
`{ exitCode, stdout, stderr }` as JSON.
