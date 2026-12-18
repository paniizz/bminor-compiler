#pragma once

#include "bminor/ast.hpp"
#include "bminor/token.hpp"

#include <string>
#include <vector>

namespace bminor {

enum class HighlightCategory {
  Default,
  Keyword,
  TypeName,
  Variable,
  FunctionName,
  IntegerLiteral,
  BooleanLiteral,
  StringLiteral,
  CharLiteral,
  Operator,
  Comment,
  Error,
};

struct HighlightSpan {
  std::size_t begin = 0;
  std::size_t end = 0;
  HighlightCategory category = HighlightCategory::Default;
};

class SyntaxHighlighter {
 public:
  // Builds highlight spans using tokens + AST context (function vs variable).
  std::vector<HighlightSpan> analyze(const std::string& source,
                                     const std::vector<Token>& tokens_with_trivia,
                                     const Program* program) const;

  std::string to_ansi(const std::string& source,
                      const std::vector<HighlightSpan>& spans) const;
  std::string to_html(const std::string& source,
                      const std::vector<HighlightSpan>& spans,
                      const std::string& title = "B-Minor") const;

 private:
  void collect_ast_overrides(const AstNode* node,
                             std::vector<HighlightSpan>& spans) const;
  HighlightCategory category_for_token(const Token& token) const;
};

const char* highlight_css_class(HighlightCategory category);
const char* ansi_code_for(HighlightCategory category);

}  // namespace bminor
