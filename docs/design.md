# Phase 1 Design Notes

## Architecture

```
source text
   │
   ▼
 Lexer  ──► Token stream (+ trivia for highlighting)
   │
   ▼
 Parser (LL recursive descent)
   │
   ▼
 AST (locations + empty type_annotation)
   │
   ▼
 Syntax Highlighter ──► ANSI / HTML
```

## Why recursive descent (LL)?

- Matches the course suggestion to remove left recursion and map non-terminals to functions.
- Easy panic-mode recovery with clear synchronization points.
- Straightforward AST construction in C++.

## Lexer decisions

- Hand-written scanner (no Flex) so longest-match and error recovery are explicit.
- Two-character operators are matched before one-character ones.
- Keywords are resolved after collecting an identifier lexeme.
- Comments and whitespace can be retained as trivia tokens for faithful highlighting.

## Parser decisions

- Declarations always start with `IDENT ':'`.
- Function declarations are distinguished by the `function` keyword after `:`.
- Operator precedence is encoded in layered parse functions (no Bison `%left`).
- On error, `synchronize()` skips to `;`, `}`, or keywords `if/for/while/return/print`, or the next `IDENT ':'`.

## AST-aware highlighting

Token categories alone cannot tell variable `factorial` from call `factorial(...)`.
After parsing:

1. Build base spans from tokens (keywords, types, literals, operators, comments, errors).
2. Walk the AST and override identifier spans for `FuncDecl` names and `CallExpr` callees as **function names**.
3. Emit ANSI escape codes or HTML `<span class="...">` while preserving the original source text.
