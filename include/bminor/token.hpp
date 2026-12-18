#pragma once

#include "bminor/location.hpp"

#include <string>

namespace bminor {

enum class TokenKind {
  // Keywords
  KwArray,
  KwBoolean,
  KwChar,
  KwElse,
  KwFalse,
  KwFor,
  KwFunction,
  KwIf,
  KwInteger,
  KwPrint,
  KwReturn,
  KwString,
  KwTrue,
  KwVoid,
  KwWhile,
  KwAuto,

  // Literals & identifiers
  Identifier,
  IntegerLiteral,
  StringLiteral,
  CharLiteral,

  // Operators
  Plus,          // +
  Minus,         // -
  Star,          // *
  Slash,         // /
  Percent,       // %
  Caret,         // ^
  Bang,          // !
  Equal,         // =
  EqualEqual,    // ==
  BangEqual,     // !=
  Less,          // <
  LessEqual,     // <=
  Greater,       // >
  GreaterEqual,  // >=
  AmpAmp,        // &&
  PipePipe,      // ||
  PlusPlus,      // ++
  MinusMinus,    // --
  Question,      // ?
  Colon,         // :

  // Delimiters
  LParen,    // (
  RParen,    // )
  LBrace,    // {
  RBrace,    // }
  LBracket,  // [
  RBracket,  // ]
  Comma,     // ,
  Semicolon, // ;

  // Trivia kept for highlighting
  Comment,
  Whitespace,

  Invalid,
  EndOfFile,
};

struct Token {
  TokenKind kind = TokenKind::Invalid;
  std::string lexeme;
  SourceLocation location;
  SourceSpan span;

  bool is_keyword() const;
  bool is_type_keyword() const;
  bool is_trivia() const;
  bool is_eof() const { return kind == TokenKind::EndOfFile; }
};

const char* token_kind_name(TokenKind kind);
std::string token_to_string(const Token& token);
TokenKind keyword_kind(const std::string& text);

}  // namespace bminor
