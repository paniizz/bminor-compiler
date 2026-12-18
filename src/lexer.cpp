#include "bminor/lexer.hpp"

#include <cctype>

namespace bminor {
namespace {

bool is_ident_start(char c) {
  return std::isalpha(static_cast<unsigned char>(c)) || c == '_';
}

bool is_ident_continue(char c) {
  return std::isalnum(static_cast<unsigned char>(c)) || c == '_';
}

bool is_digit(char c) { return std::isdigit(static_cast<unsigned char>(c)); }

bool is_space(char c) {
  return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

}  // namespace

Lexer::Lexer(std::string filename, std::string source, Diagnostics& diagnostics)
    : filename_(std::move(filename)),
      source_(std::move(source)),
      diagnostics_(diagnostics) {}

char Lexer::peek(std::size_t ahead) const {
  const std::size_t index = offset_ + ahead;
  if (index >= source_.size()) {
    return '\0';
  }
  return source_[index];
}

char Lexer::advance() {
  if (is_at_end()) {
    return '\0';
  }
  const char c = source_[offset_++];
  if (c == '\n') {
    ++line_;
    column_ = 1;
  } else {
    ++column_;
  }
  return c;
}

bool Lexer::match(char expected) {
  if (peek() != expected) {
    return false;
  }
  advance();
  return true;
}

bool Lexer::is_at_end() const { return offset_ >= source_.size(); }

SourceLocation Lexer::current_location() const {
  return SourceLocation{filename_, line_, column_, offset_};
}

Token Lexer::make_token(TokenKind kind, std::size_t begin_offset,
                        const SourceLocation& begin_loc) const {
  Token token;
  token.kind = kind;
  token.lexeme = source_.substr(begin_offset, offset_ - begin_offset);
  token.location = begin_loc;
  token.span.begin = begin_loc;
  token.span.end = SourceLocation{filename_, line_, column_, offset_};
  return token;
}

std::vector<Token> Lexer::tokenize(bool keep_trivia) {
  std::vector<Token> tokens;
  while (!is_at_end()) {
    Token token = scan_token(keep_trivia);
    if (!keep_trivia && token.is_trivia()) {
      continue;
    }
    tokens.push_back(std::move(token));
  }
  Token eof;
  eof.kind = TokenKind::EndOfFile;
  eof.lexeme = "";
  eof.location = current_location();
  eof.span.begin = eof.location;
  eof.span.end = eof.location;
  tokens.push_back(std::move(eof));
  return tokens;
}

Token Lexer::scan_token(bool keep_trivia) {
  const SourceLocation begin_loc = current_location();
  const std::size_t begin_offset = offset_;
  const char c = advance();

  if (is_space(c)) {
    Token ws = scan_whitespace(begin_loc, begin_offset);
    if (!keep_trivia) {
      return ws;
    }
    return ws;
  }

  if (c == '/' && peek() == '/') {
    return scan_line_comment(begin_loc, begin_offset);
  }
  if (c == '/' && peek() == '*') {
    return scan_block_comment(begin_loc, begin_offset);
  }

  if (is_ident_start(c)) {
    return scan_identifier_or_keyword(begin_loc, begin_offset);
  }
  if (is_digit(c)) {
    return scan_number(begin_loc, begin_offset);
  }

  switch (c) {
    case '"':
      return scan_string(begin_loc, begin_offset);
    case '\'':
      return scan_char(begin_loc, begin_offset);
    case '(':
      return make_token(TokenKind::LParen, begin_offset, begin_loc);
    case ')':
      return make_token(TokenKind::RParen, begin_offset, begin_loc);
    case '{':
      return make_token(TokenKind::LBrace, begin_offset, begin_loc);
    case '}':
      return make_token(TokenKind::RBrace, begin_offset, begin_loc);
    case '[':
      return make_token(TokenKind::LBracket, begin_offset, begin_loc);
    case ']':
      return make_token(TokenKind::RBracket, begin_offset, begin_loc);
    case ',':
      return make_token(TokenKind::Comma, begin_offset, begin_loc);
    case ';':
      return make_token(TokenKind::Semicolon, begin_offset, begin_loc);
    case ':':
      return make_token(TokenKind::Colon, begin_offset, begin_loc);
    case '?':
      return make_token(TokenKind::Question, begin_offset, begin_loc);
    case '+':
      if (match('+')) {
        return make_token(TokenKind::PlusPlus, begin_offset, begin_loc);
      }
      return make_token(TokenKind::Plus, begin_offset, begin_loc);
    case '-':
      if (match('-')) {
        return make_token(TokenKind::MinusMinus, begin_offset, begin_loc);
      }
      return make_token(TokenKind::Minus, begin_offset, begin_loc);
    case '*':
      return make_token(TokenKind::Star, begin_offset, begin_loc);
    case '/':
      return make_token(TokenKind::Slash, begin_offset, begin_loc);
    case '%':
      return make_token(TokenKind::Percent, begin_offset, begin_loc);
    case '^':
      return make_token(TokenKind::Caret, begin_offset, begin_loc);
    case '!':
      if (match('=')) {
        return make_token(TokenKind::BangEqual, begin_offset, begin_loc);
      }
      return make_token(TokenKind::Bang, begin_offset, begin_loc);
    case '=':
      if (match('=')) {
        return make_token(TokenKind::EqualEqual, begin_offset, begin_loc);
      }
      return make_token(TokenKind::Equal, begin_offset, begin_loc);
    case '<':
      if (match('=')) {
        return make_token(TokenKind::LessEqual, begin_offset, begin_loc);
      }
      return make_token(TokenKind::Less, begin_offset, begin_loc);
    case '>':
      if (match('=')) {
        return make_token(TokenKind::GreaterEqual, begin_offset, begin_loc);
      }
      return make_token(TokenKind::Greater, begin_offset, begin_loc);
    case '&':
      if (match('&')) {
        return make_token(TokenKind::AmpAmp, begin_offset, begin_loc);
      }
      diagnostics_.error(begin_loc, "unexpected '&'; did you mean '&&'?");
      return make_token(TokenKind::Invalid, begin_offset, begin_loc);
    case '|':
      if (match('|')) {
        return make_token(TokenKind::PipePipe, begin_offset, begin_loc);
      }
      diagnostics_.error(begin_loc, "unexpected '|'; did you mean '||'?");
      return make_token(TokenKind::Invalid, begin_offset, begin_loc);
    default:
      diagnostics_.error(begin_loc,
                         "invalid character '" + std::string(1, c) + "'");
      return make_token(TokenKind::Invalid, begin_offset, begin_loc);
  }
}

Token Lexer::scan_whitespace(const SourceLocation& begin_loc,
                             std::size_t begin_offset) {
  while (is_space(peek())) {
    advance();
  }
  return make_token(TokenKind::Whitespace, begin_offset, begin_loc);
}

Token Lexer::scan_identifier_or_keyword(const SourceLocation& begin_loc,
                                        std::size_t begin_offset) {
  while (is_ident_continue(peek())) {
    advance();
  }
  const std::string text = source_.substr(begin_offset, offset_ - begin_offset);
  if (text.size() > 255) {
    diagnostics_.error(begin_loc, "identifier exceeds 255 characters");
  }
  return make_token(keyword_kind(text), begin_offset, begin_loc);
}

Token Lexer::scan_number(const SourceLocation& begin_loc,
                         std::size_t begin_offset) {
  while (is_digit(peek())) {
    advance();
  }
  return make_token(TokenKind::IntegerLiteral, begin_offset, begin_loc);
}

Token Lexer::scan_string(const SourceLocation& begin_loc,
                         std::size_t begin_offset) {
  bool closed = false;
  while (!is_at_end()) {
    const char c = peek();
    if (c == '"') {
      advance();
      closed = true;
      break;
    }
    if (c == '\n') {
      break;
    }
    if (c == '\\') {
      advance();
      if (!is_at_end() && peek() != '\n') {
        advance();
      }
      continue;
    }
    advance();
  }

  Token token = make_token(TokenKind::StringLiteral, begin_offset, begin_loc);
  if (!closed) {
    diagnostics_.error(begin_loc, "unterminated string literal");
    token.kind = TokenKind::Invalid;
  } else if (token.lexeme.size() > 257) {  // quotes + 255 chars
    diagnostics_.error(begin_loc, "string literal exceeds 255 characters");
  }
  return token;
}

Token Lexer::scan_char(const SourceLocation& begin_loc,
                       std::size_t begin_offset) {
  bool closed = false;
  if (!is_at_end()) {
    if (peek() == '\\') {
      advance();
      if (!is_at_end() && peek() != '\n') {
        advance();
      }
    } else if (peek() != '\'' && peek() != '\n') {
      advance();
    }
  }
  if (peek() == '\'') {
    advance();
    closed = true;
  }

  Token token = make_token(TokenKind::CharLiteral, begin_offset, begin_loc);
  if (!closed) {
    diagnostics_.error(begin_loc, "unterminated character literal");
    token.kind = TokenKind::Invalid;
  }
  return token;
}

Token Lexer::scan_line_comment(const SourceLocation& begin_loc,
                               std::size_t begin_offset) {
  advance();  // consume second '/'
  while (!is_at_end() && peek() != '\n') {
    advance();
  }
  return make_token(TokenKind::Comment, begin_offset, begin_loc);
}

Token Lexer::scan_block_comment(const SourceLocation& begin_loc,
                                std::size_t begin_offset) {
  advance();  // consume '*'
  bool closed = false;
  while (!is_at_end()) {
    if (peek() == '*' && peek(1) == '/') {
      advance();
      advance();
      closed = true;
      break;
    }
    advance();
  }
  Token token = make_token(TokenKind::Comment, begin_offset, begin_loc);
  if (!closed) {
    diagnostics_.error(begin_loc, "unterminated block comment");
    token.kind = TokenKind::Invalid;
  }
  return token;
}

}  // namespace bminor
