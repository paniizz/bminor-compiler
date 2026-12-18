# B-Minor Lexical Rules (Phase 1)

Lexer strategy: hand-written scanner with **longest match** and **keyword-before-identifier** priority.

## Regular expressions / formal patterns

| Category | Pattern / rule | Notes |
|---|---|---|
| Whitespace | `[ \t\r\n]+` | Tracked for locations; discarded unless trivia mode |
| Line comment | `//[^\n]*` | Kept as `COMMENT` trivia for highlighting |
| Block comment | `/\*([\s\S]*?)\*/` | Unterminated block comment → `INVALID` + error |
| Identifier | `[A-Za-z_][A-Za-z0-9_]*` | Max length 255 |
| Keyword | exact match against reserved set | Checked after identifier match |
| Integer literal | `[0-9]+` | Leading `+`/`-` are separate operator tokens |
| String literal | `"([^"\\\n]|\\.)*"` | Unterminated / newline → error |
| Char literal | `'([^'\\\n]|\\.)'` | Unterminated → error |
| Operators (2-char first) | `==`, `!=`, `<=`, `>=`, `&&`, `\|\|`, `++`, `--` | Longest match |
| Operators (1-char) | `+ - * / % ^ ! = < > ?` | |
| Delimiters | `( ) { } [ ] , ; :` | |

## Keywords

```
array auto boolean char else false for function if integer
print return string true void while
```

## Longest match examples

- `<=` → one token `OP(<=)`, never `<` then `=`
- `==` → `OP(==)`
- `++` → `OP(++)`

## Priority

If text matches both identifier and keyword patterns, the keyword wins:

- `return` → `KW(return)`
- `returned` → `IDENT(returned)`

## Error recovery

- Unknown character `@` → emit `INVALID('@')`, report location, continue
- Unterminated string/comment → `INVALID` + diagnostic, continue
