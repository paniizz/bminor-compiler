#include "bminor/parser.hpp"

#include <utility>

namespace bminor {

Parser::Parser(std::vector<Token> tokens, Diagnostics& diagnostics)
    : tokens_(std::move(tokens)), diagnostics_(diagnostics) {}

const Token& Parser::peek(std::size_t ahead) const {
  const std::size_t index = current_ + ahead;
  if (index >= tokens_.size()) {
    return tokens_.back();
  }
  return tokens_[index];
}

const Token& Parser::previous() const {
  return tokens_[current_ == 0 ? 0 : current_ - 1];
}

bool Parser::is_at_end() const { return peek().kind == TokenKind::EndOfFile; }

bool Parser::check(TokenKind kind) const { return peek().kind == kind; }

bool Parser::match(TokenKind kind) {
  if (!check(kind)) {
    return false;
  }
  advance();
  return true;
}

bool Parser::match_any(std::initializer_list<TokenKind> kinds) {
  for (TokenKind kind : kinds) {
    if (check(kind)) {
      advance();
      return true;
    }
  }
  return false;
}

const Token& Parser::advance() {
  if (!is_at_end()) {
    ++current_;
  }
  return previous();
}

const Token& Parser::consume(TokenKind kind, const std::string& message) {
  if (check(kind)) {
    return advance();
  }
  error_at(peek(), message);
  return peek();
}

void Parser::error_at(const Token& token, const std::string& message) {
  diagnostics_.error(token.location, "parse error: " + message);
}

void Parser::synchronize() {
  // Panic-mode recovery: skip tokens until a synchronization point.
  while (!is_at_end()) {
    if (previous().kind == TokenKind::Semicolon) {
      return;
    }
    switch (peek().kind) {
      case TokenKind::KwIf:
      case TokenKind::KwFor:
      case TokenKind::KwWhile:
      case TokenKind::KwReturn:
      case TokenKind::KwPrint:
      case TokenKind::RBrace:
        return;
      default:
        break;
    }
    // A new top-level declaration often starts with IDENT ':' .
    if (check(TokenKind::Identifier) && peek(1).kind == TokenKind::Colon) {
      return;
    }
    advance();
  }
}

bool Parser::looks_like_declaration() const {
  return check(TokenKind::Identifier) && peek(1).kind == TokenKind::Colon;
}

std::unique_ptr<Program> Parser::parse_program() {
  std::vector<DeclPtr> decls;
  SourceLocation loc = peek().location;
  while (!is_at_end()) {
    try {
      DeclPtr decl = parse_declaration();
      if (decl) {
        decls.push_back(std::move(decl));
      } else {
        synchronize();
      }
    } catch (...) {
      synchronize();
    }
  }
  return std::make_unique<Program>(std::move(loc), std::move(decls));
}

DeclPtr Parser::parse_declaration() {
  if (!looks_like_declaration()) {
    error_at(peek(), "expected declaration of the form 'name: type'");
    synchronize();
    return nullptr;
  }
  return parse_named_declaration();
}

DeclPtr Parser::parse_named_declaration() {
  Token name = consume(TokenKind::Identifier, "expected identifier");
  consume(TokenKind::Colon, "expected ':' after declaration name");

  // function ...
  if (match(TokenKind::KwFunction)) {
    TypePtr return_type = parse_atomic_or_void_type();
    consume(TokenKind::LParen, "expected '(' after function return type");
    std::vector<DeclPtr> params;
    if (!check(TokenKind::RParen)) {
      params = parse_parameter_list();
    }
    consume(TokenKind::RParen, "expected ')' after parameter list");

    StmtPtr body = nullptr;
    if (match(TokenKind::Equal)) {
      body = parse_block();
    } else {
      consume(TokenKind::Semicolon, "expected ';' after function prototype");
    }
    return std::make_unique<FuncDecl>(name.location, name.lexeme,
                                      std::move(return_type), std::move(params),
                                      std::move(body));
  }

  TypePtr type = parse_type();
  ExprPtr init = nullptr;
  if (match(TokenKind::Equal)) {
    if (check(TokenKind::LBrace)) {
      init = parse_array_literal();
    } else {
      init = parse_expression();
    }
  }
  consume(TokenKind::Semicolon, "expected ';' after variable declaration");
  return std::make_unique<VarDecl>(name.location, name.lexeme, std::move(type),
                                   std::move(init));
}

TypePtr Parser::parse_atomic_or_void_type() {
  Token token = peek();
  if (match_any({TokenKind::KwInteger, TokenKind::KwBoolean, TokenKind::KwChar,
                 TokenKind::KwString, TokenKind::KwVoid, TokenKind::KwAuto})) {
    return std::make_unique<NamedType>(token.location, previous().lexeme);
  }
  error_at(token, "expected a type name");
  return std::make_unique<NamedType>(token.location, "<error>");
}

TypePtr Parser::parse_type() {
  if (match(TokenKind::KwArray)) {
    SourceLocation loc = previous().location;
    consume(TokenKind::LBracket, "expected '[' after 'array'");
    ExprPtr size = nullptr;
    if (!check(TokenKind::RBracket)) {
      size = parse_expression();
    }
    consume(TokenKind::RBracket, "expected ']' after array size");
    TypePtr element = parse_type();
    return std::make_unique<ArrayType>(std::move(loc), std::move(size),
                                       std::move(element));
  }
  return parse_atomic_or_void_type();
}

std::vector<DeclPtr> Parser::parse_parameter_list() {
  std::vector<DeclPtr> params;
  do {
    params.push_back(parse_parameter());
  } while (match(TokenKind::Comma));
  return params;
}

DeclPtr Parser::parse_parameter() {
  Token name = consume(TokenKind::Identifier, "expected parameter name");
  consume(TokenKind::Colon, "expected ':' after parameter name");
  TypePtr type = parse_type();
  return std::make_unique<ParamDecl>(name.location, name.lexeme,
                                     std::move(type));
}

StmtPtr Parser::parse_statement() {
  if (check(TokenKind::LBrace)) {
    return parse_block();
  }
  if (check(TokenKind::KwIf)) {
    return parse_if_statement();
  }
  if (check(TokenKind::KwFor)) {
    return parse_for_statement();
  }
  if (check(TokenKind::KwWhile)) {
    return parse_while_statement();
  }
  if (check(TokenKind::KwReturn)) {
    return parse_return_statement();
  }
  if (check(TokenKind::KwPrint)) {
    return parse_print_statement();
  }
  if (looks_like_declaration()) {
    DeclPtr decl = parse_named_declaration();
    SourceLocation loc = decl ? decl->location : peek().location;
    return std::make_unique<DeclStmt>(std::move(loc), std::move(decl));
  }
  return parse_expression_statement();
}

StmtPtr Parser::parse_block() {
  Token lbrace = consume(TokenKind::LBrace, "expected '{'");
  std::vector<StmtPtr> statements;
  while (!check(TokenKind::RBrace) && !is_at_end()) {
    StmtPtr stmt = parse_statement();
    if (stmt) {
      statements.push_back(std::move(stmt));
    } else {
      synchronize();
      if (check(TokenKind::RBrace) || is_at_end()) {
        break;
      }
    }
  }
  consume(TokenKind::RBrace, "expected '}' after block");
  return std::make_unique<BlockStmt>(lbrace.location, std::move(statements));
}

StmtPtr Parser::parse_if_statement() {
  Token kw = consume(TokenKind::KwIf, "expected 'if'");
  consume(TokenKind::LParen, "expected '(' after 'if'");
  ExprPtr condition = parse_expression();
  consume(TokenKind::RParen, "expected ')' after if condition");
  StmtPtr then_branch = parse_statement();
  StmtPtr else_branch = nullptr;
  if (match(TokenKind::KwElse)) {
    else_branch = parse_statement();
  }
  return std::make_unique<IfStmt>(kw.location, std::move(condition),
                                  std::move(then_branch),
                                  std::move(else_branch));
}

StmtPtr Parser::parse_for_statement() {
  Token kw = consume(TokenKind::KwFor, "expected 'for'");
  consume(TokenKind::LParen, "expected '(' after 'for'");

  ExprPtr init = nullptr;
  if (!check(TokenKind::Semicolon)) {
    init = parse_expression();
  }
  consume(TokenKind::Semicolon, "expected ';' after for-loop initializer");

  ExprPtr condition = nullptr;
  if (!check(TokenKind::Semicolon)) {
    condition = parse_expression();
  }
  consume(TokenKind::Semicolon, "expected ';' after for-loop condition");

  ExprPtr increment = nullptr;
  if (!check(TokenKind::RParen)) {
    increment = parse_expression();
  }
  consume(TokenKind::RParen, "expected ')' after for-loop clauses");
  StmtPtr body = parse_statement();
  return std::make_unique<ForStmt>(kw.location, std::move(init),
                                   std::move(condition), std::move(increment),
                                   std::move(body));
}

StmtPtr Parser::parse_while_statement() {
  Token kw = consume(TokenKind::KwWhile, "expected 'while'");
  consume(TokenKind::LParen, "expected '(' after 'while'");
  ExprPtr condition = parse_expression();
  consume(TokenKind::RParen, "expected ')' after while condition");
  StmtPtr body = parse_statement();
  return std::make_unique<WhileStmt>(kw.location, std::move(condition),
                                     std::move(body));
}

StmtPtr Parser::parse_return_statement() {
  Token kw = consume(TokenKind::KwReturn, "expected 'return'");
  ExprPtr value = nullptr;
  if (!check(TokenKind::Semicolon)) {
    value = parse_expression();
  }
  consume(TokenKind::Semicolon, "expected ';' after return");
  return std::make_unique<ReturnStmt>(kw.location, std::move(value));
}

StmtPtr Parser::parse_print_statement() {
  Token kw = consume(TokenKind::KwPrint, "expected 'print'");
  std::vector<ExprPtr> args;
  if (!check(TokenKind::Semicolon)) {
    do {
      args.push_back(parse_expression());
    } while (match(TokenKind::Comma));
  }
  consume(TokenKind::Semicolon, "expected ';' after print statement");
  return std::make_unique<PrintStmt>(kw.location, std::move(args));
}

StmtPtr Parser::parse_expression_statement() {
  ExprPtr expr = parse_expression();
  SourceLocation loc = expr ? expr->location : peek().location;
  consume(TokenKind::Semicolon, "expected ';' after expression");
  return std::make_unique<ExpressionStmt>(std::move(loc), std::move(expr));
}

ExprPtr Parser::parse_expression() { return parse_assignment(); }

ExprPtr Parser::parse_assignment() {
  ExprPtr expr = parse_ternary();
  if (match(TokenKind::Equal)) {
    ExprPtr value = parse_assignment();
    return std::make_unique<AssignmentExpr>(expr->location, std::move(expr),
                                            std::move(value));
  }
  return expr;
}

ExprPtr Parser::parse_ternary() {
  ExprPtr expr = parse_logic_or();
  if (match(TokenKind::Question)) {
    ExprPtr then_expr = parse_expression();
    consume(TokenKind::Colon, "expected ':' in ternary expression");
    ExprPtr else_expr = parse_ternary();
    return std::make_unique<TernaryExpr>(expr->location, std::move(expr),
                                         std::move(then_expr),
                                         std::move(else_expr));
  }
  return expr;
}

ExprPtr Parser::parse_logic_or() {
  ExprPtr expr = parse_logic_and();
  while (match(TokenKind::PipePipe)) {
    ExprPtr right = parse_logic_and();
    expr = std::make_unique<BinaryExpr>(expr->location, BinaryOp::Or,
                                        std::move(expr), std::move(right));
  }
  return expr;
}

ExprPtr Parser::parse_logic_and() {
  ExprPtr expr = parse_equality();
  while (match(TokenKind::AmpAmp)) {
    ExprPtr right = parse_equality();
    expr = std::make_unique<BinaryExpr>(expr->location, BinaryOp::And,
                                        std::move(expr), std::move(right));
  }
  return expr;
}

ExprPtr Parser::parse_equality() {
  ExprPtr expr = parse_comparison();
  while (match_any({TokenKind::EqualEqual, TokenKind::BangEqual})) {
    BinaryOp op =
        previous().kind == TokenKind::EqualEqual ? BinaryOp::Eq : BinaryOp::Neq;
    ExprPtr right = parse_comparison();
    expr = std::make_unique<BinaryExpr>(expr->location, op, std::move(expr),
                                        std::move(right));
  }
  return expr;
}

ExprPtr Parser::parse_comparison() {
  ExprPtr expr = parse_term();
  while (match_any({TokenKind::Less, TokenKind::LessEqual, TokenKind::Greater,
                    TokenKind::GreaterEqual})) {
    BinaryOp op = BinaryOp::Lt;
    switch (previous().kind) {
      case TokenKind::Less: op = BinaryOp::Lt; break;
      case TokenKind::LessEqual: op = BinaryOp::Le; break;
      case TokenKind::Greater: op = BinaryOp::Gt; break;
      case TokenKind::GreaterEqual: op = BinaryOp::Ge; break;
      default: break;
    }
    ExprPtr right = parse_term();
    expr = std::make_unique<BinaryExpr>(expr->location, op, std::move(expr),
                                        std::move(right));
  }
  return expr;
}

ExprPtr Parser::parse_term() {
  ExprPtr expr = parse_factor();
  while (match_any({TokenKind::Plus, TokenKind::Minus})) {
    BinaryOp op =
        previous().kind == TokenKind::Plus ? BinaryOp::Add : BinaryOp::Sub;
    ExprPtr right = parse_factor();
    expr = std::make_unique<BinaryExpr>(expr->location, op, std::move(expr),
                                        std::move(right));
  }
  return expr;
}

ExprPtr Parser::parse_factor() {
  ExprPtr expr = parse_power();
  while (match_any({TokenKind::Star, TokenKind::Slash, TokenKind::Percent})) {
    BinaryOp op = BinaryOp::Mul;
    switch (previous().kind) {
      case TokenKind::Star: op = BinaryOp::Mul; break;
      case TokenKind::Slash: op = BinaryOp::Div; break;
      case TokenKind::Percent: op = BinaryOp::Mod; break;
      default: break;
    }
    ExprPtr right = parse_power();
    expr = std::make_unique<BinaryExpr>(expr->location, op, std::move(expr),
                                        std::move(right));
  }
  return expr;
}

ExprPtr Parser::parse_power() {
  ExprPtr expr = parse_unary();
  if (match(TokenKind::Caret)) {
    // Right-associative exponentiation.
    ExprPtr right = parse_power();
    expr = std::make_unique<BinaryExpr>(expr->location, BinaryOp::Pow,
                                        std::move(expr), std::move(right));
  }
  return expr;
}

ExprPtr Parser::parse_unary() {
  if (match(TokenKind::Bang)) {
    SourceLocation loc = previous().location;
    ExprPtr operand = parse_unary();
    return std::make_unique<UnaryExpr>(std::move(loc), UnaryOp::Not,
                                       std::move(operand));
  }
  if (match(TokenKind::Minus)) {
    SourceLocation loc = previous().location;
    ExprPtr operand = parse_unary();
    return std::make_unique<UnaryExpr>(std::move(loc), UnaryOp::Negate,
                                       std::move(operand));
  }
  return parse_postfix();
}

ExprPtr Parser::parse_postfix() {
  ExprPtr expr = parse_primary();
  while (true) {
    if (match(TokenKind::LParen)) {
      std::vector<ExprPtr> args;
      if (!check(TokenKind::RParen)) {
        args = parse_argument_list();
      }
      consume(TokenKind::RParen, "expected ')' after arguments");
      if (expr && expr->kind == AstKind::IdentifierExpr) {
        static_cast<IdentifierExpr*>(expr.get())->is_function_name = true;
      }
      expr = std::make_unique<CallExpr>(expr->location, std::move(expr),
                                        std::move(args));
    } else if (match(TokenKind::LBracket)) {
      ExprPtr index = parse_expression();
      consume(TokenKind::RBracket, "expected ']' after index");
      expr = std::make_unique<IndexExpr>(expr->location, std::move(expr),
                                         std::move(index));
    } else if (match(TokenKind::PlusPlus)) {
      expr = std::make_unique<PostfixExpr>(expr->location, PostfixOp::Increment,
                                            std::move(expr));
    } else if (match(TokenKind::MinusMinus)) {
      expr = std::make_unique<PostfixExpr>(expr->location, PostfixOp::Decrement,
                                            std::move(expr));
    } else {
      break;
    }
  }
  return expr;
}

ExprPtr Parser::parse_primary() {
  if (match(TokenKind::IntegerLiteral)) {
    return std::make_unique<IntegerLiteralExpr>(previous().location,
                                                previous().lexeme);
  }
  if (match(TokenKind::KwTrue)) {
    return std::make_unique<BooleanLiteralExpr>(previous().location, true);
  }
  if (match(TokenKind::KwFalse)) {
    return std::make_unique<BooleanLiteralExpr>(previous().location, false);
  }
  if (match(TokenKind::CharLiteral)) {
    return std::make_unique<CharLiteralExpr>(previous().location,
                                             previous().lexeme);
  }
  if (match(TokenKind::StringLiteral)) {
    return std::make_unique<StringLiteralExpr>(previous().location,
                                               previous().lexeme);
  }
  if (match(TokenKind::Identifier)) {
    return std::make_unique<IdentifierExpr>(previous().location,
                                            previous().lexeme);
  }
  if (match(TokenKind::LParen)) {
    ExprPtr expr = parse_expression();
    consume(TokenKind::RParen, "expected ')' after expression");
    return expr;
  }
  if (check(TokenKind::LBrace)) {
    return parse_array_literal();
  }

  error_at(peek(), "expected expression");
  advance();
  return std::make_unique<IntegerLiteralExpr>(previous().location, "0");
}

std::vector<ExprPtr> Parser::parse_argument_list() {
  std::vector<ExprPtr> args;
  do {
    args.push_back(parse_expression());
  } while (match(TokenKind::Comma));
  return args;
}

ExprPtr Parser::parse_array_literal() {
  Token lbrace = consume(TokenKind::LBrace, "expected '{'");
  std::vector<ExprPtr> elements;
  if (!check(TokenKind::RBrace)) {
    do {
      elements.push_back(parse_expression());
    } while (match(TokenKind::Comma));
  }
  consume(TokenKind::RBrace, "expected '}' after array literal");
  return std::make_unique<ArrayLiteralExpr>(lbrace.location,
                                            std::move(elements));
}

}  // namespace bminor
