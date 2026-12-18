#pragma once

#include "bminor/ast.hpp"
#include "bminor/diagnostics.hpp"
#include "bminor/token.hpp"

#include <memory>
#include <vector>

namespace bminor {

class Parser {
 public:
  Parser(std::vector<Token> tokens, Diagnostics& diagnostics);

  std::unique_ptr<Program> parse_program();

 private:
  const Token& peek(std::size_t ahead = 0) const;
  const Token& previous() const;
  bool is_at_end() const;
  bool check(TokenKind kind) const;
  bool match(TokenKind kind);
  bool match_any(std::initializer_list<TokenKind> kinds);
  const Token& advance();
  const Token& consume(TokenKind kind, const std::string& message);
  void error_at(const Token& token, const std::string& message);
  void synchronize();

  DeclPtr parse_declaration();
  DeclPtr parse_named_declaration();
  TypePtr parse_type();
  TypePtr parse_atomic_or_void_type();
  std::vector<DeclPtr> parse_parameter_list();
  DeclPtr parse_parameter();

  StmtPtr parse_statement();
  StmtPtr parse_block();
  StmtPtr parse_if_statement();
  StmtPtr parse_for_statement();
  StmtPtr parse_while_statement();
  StmtPtr parse_return_statement();
  StmtPtr parse_print_statement();
  StmtPtr parse_expression_statement();

  ExprPtr parse_expression();
  ExprPtr parse_assignment();
  ExprPtr parse_ternary();
  ExprPtr parse_logic_or();
  ExprPtr parse_logic_and();
  ExprPtr parse_equality();
  ExprPtr parse_comparison();
  ExprPtr parse_term();
  ExprPtr parse_factor();
  ExprPtr parse_power();
  ExprPtr parse_unary();
  ExprPtr parse_postfix();
  ExprPtr parse_primary();
  std::vector<ExprPtr> parse_argument_list();
  ExprPtr parse_array_literal();

  bool looks_like_declaration() const;

  std::vector<Token> tokens_;
  Diagnostics& diagnostics_;
  std::size_t current_ = 0;
};

}  // namespace bminor
