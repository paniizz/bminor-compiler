#pragma once

#include "bminor/location.hpp"
#include "bminor/token.hpp"

#include <memory>
#include <optional>
#include <ostream>
#include <string>
#include <vector>

namespace bminor {

struct Type;
struct Expr;
struct Stmt;
struct Decl;

using TypePtr = std::unique_ptr<Type>;
using ExprPtr = std::unique_ptr<Expr>;
using StmtPtr = std::unique_ptr<Stmt>;
using DeclPtr = std::unique_ptr<Decl>;

enum class AstKind {
  // Types
  NamedType,
  ArrayType,
  FunctionType,

  // Expressions
  IntegerLiteralExpr,
  BooleanLiteralExpr,
  CharLiteralExpr,
  StringLiteralExpr,
  IdentifierExpr,
  UnaryExpr,
  BinaryExpr,
  AssignmentExpr,
  CallExpr,
  IndexExpr,
  TernaryExpr,
  ArrayLiteralExpr,
  PostfixExpr,

  // Statements
  ExpressionStmt,
  BlockStmt,
  IfStmt,
  ForStmt,
  WhileStmt,
  ReturnStmt,
  PrintStmt,
  DeclStmt,

  // Declarations
  VarDecl,
  FuncDecl,
  ParamDecl,

  Program,
};

struct AstNode {
  AstKind kind;
  SourceLocation location;
  // Filled by later semantic analysis; nullopt in phase 1.
  std::optional<std::string> type_annotation;

  explicit AstNode(AstKind k, SourceLocation loc)
      : kind(k), location(std::move(loc)) {}
  virtual ~AstNode() = default;
};

struct Type : AstNode {
  using AstNode::AstNode;
};

struct NamedType : Type {
  std::string name;
  NamedType(SourceLocation loc, std::string n)
      : Type(AstKind::NamedType, std::move(loc)), name(std::move(n)) {}
};

struct ArrayType : Type {
  ExprPtr size;  // nullptr for unsized parameter arrays: array [] T
  TypePtr element;
  ArrayType(SourceLocation loc, ExprPtr sz, TypePtr elem)
      : Type(AstKind::ArrayType, std::move(loc)),
        size(std::move(sz)),
        element(std::move(elem)) {}
};

struct FunctionType : Type {
  TypePtr return_type;
  std::vector<DeclPtr> params;
  FunctionType(SourceLocation loc, TypePtr ret, std::vector<DeclPtr> ps)
      : Type(AstKind::FunctionType, std::move(loc)),
        return_type(std::move(ret)),
        params(std::move(ps)) {}
};

struct Expr : AstNode {
  using AstNode::AstNode;
};

struct IntegerLiteralExpr : Expr {
  std::string value;
  IntegerLiteralExpr(SourceLocation loc, std::string v)
      : Expr(AstKind::IntegerLiteralExpr, std::move(loc)), value(std::move(v)) {}
};

struct BooleanLiteralExpr : Expr {
  bool value;
  BooleanLiteralExpr(SourceLocation loc, bool v)
      : Expr(AstKind::BooleanLiteralExpr, std::move(loc)), value(v) {}
};

struct CharLiteralExpr : Expr {
  std::string lexeme;
  CharLiteralExpr(SourceLocation loc, std::string lx)
      : Expr(AstKind::CharLiteralExpr, std::move(loc)), lexeme(std::move(lx)) {}
};

struct StringLiteralExpr : Expr {
  std::string lexeme;
  StringLiteralExpr(SourceLocation loc, std::string lx)
      : Expr(AstKind::StringLiteralExpr, std::move(loc)), lexeme(std::move(lx)) {}
};

struct IdentifierExpr : Expr {
  std::string name;
  // Used by highlighter: true when this identifier is a function callee/name.
  bool is_function_name = false;
  IdentifierExpr(SourceLocation loc, std::string n)
      : Expr(AstKind::IdentifierExpr, std::move(loc)), name(std::move(n)) {}
};

enum class UnaryOp { Negate, Not };

struct UnaryExpr : Expr {
  UnaryOp op;
  ExprPtr operand;
  UnaryExpr(SourceLocation loc, UnaryOp o, ExprPtr e)
      : Expr(AstKind::UnaryExpr, std::move(loc)),
        op(o),
        operand(std::move(e)) {}
};

enum class BinaryOp {
  Add,
  Sub,
  Mul,
  Div,
  Mod,
  Pow,
  Eq,
  Neq,
  Lt,
  Le,
  Gt,
  Ge,
  And,
  Or
};

struct BinaryExpr : Expr {
  BinaryOp op;
  ExprPtr left;
  ExprPtr right;
  BinaryExpr(SourceLocation loc, BinaryOp o, ExprPtr l, ExprPtr r)
      : Expr(AstKind::BinaryExpr, std::move(loc)),
        op(o),
        left(std::move(l)),
        right(std::move(r)) {}
};

struct AssignmentExpr : Expr {
  ExprPtr target;
  ExprPtr value;
  AssignmentExpr(SourceLocation loc, ExprPtr t, ExprPtr v)
      : Expr(AstKind::AssignmentExpr, std::move(loc)),
        target(std::move(t)),
        value(std::move(v)) {}
};

struct CallExpr : Expr {
  ExprPtr callee;
  std::vector<ExprPtr> args;
  CallExpr(SourceLocation loc, ExprPtr c, std::vector<ExprPtr> a)
      : Expr(AstKind::CallExpr, std::move(loc)),
        callee(std::move(c)),
        args(std::move(a)) {}
};

struct IndexExpr : Expr {
  ExprPtr array;
  ExprPtr index;
  IndexExpr(SourceLocation loc, ExprPtr a, ExprPtr i)
      : Expr(AstKind::IndexExpr, std::move(loc)),
        array(std::move(a)),
        index(std::move(i)) {}
};

struct TernaryExpr : Expr {
  ExprPtr condition;
  ExprPtr then_expr;
  ExprPtr else_expr;
  TernaryExpr(SourceLocation loc, ExprPtr c, ExprPtr t, ExprPtr e)
      : Expr(AstKind::TernaryExpr, std::move(loc)),
        condition(std::move(c)),
        then_expr(std::move(t)),
        else_expr(std::move(e)) {}
};

struct ArrayLiteralExpr : Expr {
  std::vector<ExprPtr> elements;
  ArrayLiteralExpr(SourceLocation loc, std::vector<ExprPtr> elems)
      : Expr(AstKind::ArrayLiteralExpr, std::move(loc)),
        elements(std::move(elems)) {}
};

enum class PostfixOp { Increment, Decrement };

struct PostfixExpr : Expr {
  PostfixOp op;
  ExprPtr operand;
  PostfixExpr(SourceLocation loc, PostfixOp o, ExprPtr e)
      : Expr(AstKind::PostfixExpr, std::move(loc)),
        op(o),
        operand(std::move(e)) {}
};

struct Stmt : AstNode {
  using AstNode::AstNode;
};

struct ExpressionStmt : Stmt {
  ExprPtr expression;
  ExpressionStmt(SourceLocation loc, ExprPtr e)
      : Stmt(AstKind::ExpressionStmt, std::move(loc)),
        expression(std::move(e)) {}
};

struct BlockStmt : Stmt {
  std::vector<StmtPtr> statements;
  BlockStmt(SourceLocation loc, std::vector<StmtPtr> stmts)
      : Stmt(AstKind::BlockStmt, std::move(loc)),
        statements(std::move(stmts)) {}
};

struct IfStmt : Stmt {
  ExprPtr condition;
  StmtPtr then_branch;
  StmtPtr else_branch;  // may be null
  IfStmt(SourceLocation loc, ExprPtr c, StmtPtr t, StmtPtr e)
      : Stmt(AstKind::IfStmt, std::move(loc)),
        condition(std::move(c)),
        then_branch(std::move(t)),
        else_branch(std::move(e)) {}
};

struct ForStmt : Stmt {
  ExprPtr init;
  ExprPtr condition;
  ExprPtr increment;
  StmtPtr body;
  ForStmt(SourceLocation loc, ExprPtr i, ExprPtr c, ExprPtr inc, StmtPtr b)
      : Stmt(AstKind::ForStmt, std::move(loc)),
        init(std::move(i)),
        condition(std::move(c)),
        increment(std::move(inc)),
        body(std::move(b)) {}
};

struct WhileStmt : Stmt {
  ExprPtr condition;
  StmtPtr body;
  WhileStmt(SourceLocation loc, ExprPtr c, StmtPtr b)
      : Stmt(AstKind::WhileStmt, std::move(loc)),
        condition(std::move(c)),
        body(std::move(b)) {}
};

struct ReturnStmt : Stmt {
  ExprPtr value;  // may be null
  ReturnStmt(SourceLocation loc, ExprPtr v)
      : Stmt(AstKind::ReturnStmt, std::move(loc)), value(std::move(v)) {}
};

struct PrintStmt : Stmt {
  std::vector<ExprPtr> arguments;
  PrintStmt(SourceLocation loc, std::vector<ExprPtr> args)
      : Stmt(AstKind::PrintStmt, std::move(loc)),
        arguments(std::move(args)) {}
};

struct Decl : AstNode {
  std::string name;
  Decl(AstKind k, SourceLocation loc, std::string n)
      : AstNode(k, std::move(loc)), name(std::move(n)) {}
};

struct DeclStmt : Stmt {
  DeclPtr declaration;
  DeclStmt(SourceLocation loc, DeclPtr d)
      : Stmt(AstKind::DeclStmt, std::move(loc)), declaration(std::move(d)) {}
};

struct ParamDecl : Decl {
  TypePtr type;
  ParamDecl(SourceLocation loc, std::string n, TypePtr t)
      : Decl(AstKind::ParamDecl, std::move(loc), std::move(n)),
        type(std::move(t)) {}
};

struct VarDecl : Decl {
  TypePtr type;
  ExprPtr initializer;  // may be null
  VarDecl(SourceLocation loc, std::string n, TypePtr t, ExprPtr init)
      : Decl(AstKind::VarDecl, std::move(loc), std::move(n)),
        type(std::move(t)),
        initializer(std::move(init)) {}
};

struct FuncDecl : Decl {
  TypePtr return_type;
  std::vector<DeclPtr> params;
  StmtPtr body;  // null for prototypes
  FuncDecl(SourceLocation loc, std::string n, TypePtr ret,
           std::vector<DeclPtr> ps, StmtPtr b)
      : Decl(AstKind::FuncDecl, std::move(loc), std::move(n)),
        return_type(std::move(ret)),
        params(std::move(ps)),
        body(std::move(b)) {}
};

struct Program : AstNode {
  std::vector<DeclPtr> declarations;
  Program(SourceLocation loc, std::vector<DeclPtr> decls)
      : AstNode(AstKind::Program, std::move(loc)),
        declarations(std::move(decls)) {}
};

std::string binary_op_to_string(BinaryOp op);
std::string unary_op_to_string(UnaryOp op);
void print_ast(const AstNode& node, std::ostream& out, int indent = 0);

}  // namespace bminor
