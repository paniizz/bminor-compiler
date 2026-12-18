#pragma once

#include "bminor/diagnostics.hpp"
#include "bminor/token.hpp"

#include <string>
#include <vector>

namespace bminor {

class Lexer {
 public:
  Lexer(std::string filename, std::string source, Diagnostics& diagnostics);

  // Returns all tokens including comments/whitespace when keep_trivia is true.
  std::vector<Token> tokenize(bool keep_trivia = false);

 private:
  char peek(std::size_t ahead = 0) const;
  char advance();
  bool match(char expected);
  bool is_at_end() const;
  SourceLocation current_location() const;

  Token make_token(TokenKind kind, std::size_t begin_offset,
                   const SourceLocation& begin_loc) const;
  Token scan_token(bool keep_trivia);
  Token scan_identifier_or_keyword(const SourceLocation& begin_loc,
                                   std::size_t begin_offset);
  Token scan_number(const SourceLocation& begin_loc, std::size_t begin_offset);
  Token scan_string(const SourceLocation& begin_loc, std::size_t begin_offset);
  Token scan_char(const SourceLocation& begin_loc, std::size_t begin_offset);
  Token scan_line_comment(const SourceLocation& begin_loc,
                          std::size_t begin_offset);
  Token scan_block_comment(const SourceLocation& begin_loc,
                           std::size_t begin_offset);
  Token scan_whitespace(const SourceLocation& begin_loc,
                        std::size_t begin_offset);

  std::string filename_;
  std::string source_;
  Diagnostics& diagnostics_;
  std::size_t offset_ = 0;
  std::size_t line_ = 1;
  std::size_t column_ = 1;
};

}  // namespace bminor
