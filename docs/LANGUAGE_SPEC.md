# ThermoPath Language Specification

## 1. Introduction

ThermoPath is a domain-specific programming language
for evaluating pedestrian routes based on heat exposure,
shade coverage, and water availability.

## 2. Data Types

| Type | Description |
|---|---|
| STRING | Text values |
| NUMBER | Numeric values |
| BOOLEAN | YES or NO |

## 3. Core Components

- Program declaration
- City declaration
- Zone declaration
- Route declaration
- Policy declaration
- Route evaluation

## 4. Semantic Rules

- Zone names must be unique.
- Route references must exist.
- Heat cannot be negative.
- Shade must be between 0 and 100.
- Boolean values must be YES or NO.
- Route evaluation must reference a declared policy.

## 5. Compiler Pipeline

1. Lexical Analysis
2. Syntax Analysis
3. Abstract Syntax Tree
4. Semantic Analysis
5. Intermediate Code Generation
6. Execution