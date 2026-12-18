# B-Minor Compiler — Phase 1

Front-end for the B-Minor language (Amirkabir Compiler Design course):

- Hand-written **Lexer** (longest match + keyword priority + error recovery)
- **LL recursive-descent Parser** with panic-mode recovery
- **AST** with source locations and empty type annotations
- **AST-aware syntax highlighting** (ANSI terminal + HTML/CSS)
- Documented **EBNF grammar** and lexical rules

Implementation language: **C++17** (standard library only).

## Build

```bash
make
```

## Usage

```bash
./bminor --scan examples/factorial.bminor
./bminor --parse examples/factorial.bminor
./bminor --ast examples/factorial.bminor
./bminor --highlight-ansi examples/factorial.bminor
./bminor --highlight-html examples/factorial.bminor out.html
```

## Tests

```bash
make test
```

## Documentation

- [`docs/grammar.ebnf`](docs/grammar.ebnf) — full Phase-1 EBNF
- [`docs/tokens.md`](docs/tokens.md) — token categories and regexes
- [`docs/design.md`](docs/design.md) — architecture and design choices

## Repository policy

This repository is the single Git history for all three project phases.
Phase 1 delivery tag: `phase1-final`.
