#include "bminor/ast.hpp"

#include <ostream>

namespace bminor {
namespace {

void indent_line(std::ostream& out, int indent) {
  for (int i = 0; i < indent; ++i) {
    out << "  ";
  }
}

void print_expr(const Expr* expr, std::ostream& out, int indent);
void print_stmt(const Stmt* stmt, std::ostream& out, int indent);
void print_type(const Type* type, std::ostream& out, int indent);
void print_decl(const Decl* decl, std::ostream& out, int indent);

void print_expr(const Expr* expr, std::ostream& out, int indent) {
  if (!expr) {
    indent_line(out, indent);
    out << "<null-expr>\n";
    return;
  }
  indent_line(out, indent);
  switch (expr->kind) {
    case AstKind::IntegerLiteralExpr: {
      const auto* e = static_cast<const IntegerLiteralExpr*>(expr);
      out << "IntLiteral(value=" << e->value << ", loc=" << e->location.line
          << ":" << e->location.column << ")\n";
      break;
    }
    case AstKind::BooleanLiteralExpr: {
      const auto* e = static_cast<const BooleanLiteralExpr*>(expr);
      out << "BoolLiteral(value=" << (e->value ? "true" : "false")
          << ", loc=" << e->location.line << ":" << e->location.column << ")\n";
      break;
    }
    case AstKind::CharLiteralExpr: {
      const auto* e = static_cast<const CharLiteralExpr*>(expr);
      out << "CharLiteral(lexeme=" << e->lexeme
          << ", loc=" << e->location.line << ":" << e->location.column << ")\n";
      break;
    }
    case AstKind::StringLiteralExpr: {
      const auto* e = static_cast<const StringLiteralExpr*>(expr);
      out << "StringLiteral(lexeme=" << e->lexeme
          << ", loc=" << e->location.line << ":" << e->location.column << ")\n";
      break;
    }
    case AstKind::IdentifierExpr: {
      const auto* e = static_cast<const IdentifierExpr*>(expr);
      out << "Identifier(name='" << e->name
          << "', is_function=" << (e->is_function_name ? "true" : "false")
          << ", loc=" << e->location.line << ":" << e->location.column << ")\n";
      break;
    }
    case AstKind::UnaryExpr: {
      const auto* e = static_cast<const UnaryExpr*>(expr);
      out << "UnaryExpr(op='" << unary_op_to_string(e->op) << "')\n";
      print_expr(e->operand.get(), out, indent + 1);
      break;
    }
    case AstKind::BinaryExpr: {
      const auto* e = static_cast<const BinaryExpr*>(expr);
      out << "BinaryExpr(op='" << binary_op_to_string(e->op) << "')\n";
      print_expr(e->left.get(), out, indent + 1);
      print_expr(e->right.get(), out, indent + 1);
      break;
    }
    case AstKind::AssignmentExpr: {
      const auto* e = static_cast<const AssignmentExpr*>(expr);
      out << "AssignmentExpr\n";
      print_expr(e->target.get(), out, indent + 1);
      print_expr(e->value.get(), out, indent + 1);
      break;
    }
    case AstKind::CallExpr: {
      const auto* e = static_cast<const CallExpr*>(expr);
      out << "CallExpr\n";
      print_expr(e->callee.get(), out, indent + 1);
      for (const auto& arg : e->args) {
        print_expr(arg.get(), out, indent + 1);
      }
      break;
    }
    case AstKind::IndexExpr: {
      const auto* e = static_cast<const IndexExpr*>(expr);
      out << "IndexExpr\n";
      print_expr(e->array.get(), out, indent + 1);
      print_expr(e->index.get(), out, indent + 1);
      break;
    }
    case AstKind::TernaryExpr: {
      const auto* e = static_cast<const TernaryExpr*>(expr);
      out << "TernaryExpr\n";
      print_expr(e->condition.get(), out, indent + 1);
      print_expr(e->then_expr.get(), out, indent + 1);
      print_expr(e->else_expr.get(), out, indent + 1);
      break;
    }
    case AstKind::ArrayLiteralExpr: {
      const auto* e = static_cast<const ArrayLiteralExpr*>(expr);
      out << "ArrayLiteralExpr\n";
      for (const auto& el : e->elements) {
        print_expr(el.get(), out, indent + 1);
      }
      break;
    }
    case AstKind::PostfixExpr: {
      const auto* e = static_cast<const PostfixExpr*>(expr);
      out << "PostfixExpr(op='"
          << (e->op == PostfixOp::Increment ? "++" : "--") << "')\n";
      print_expr(e->operand.get(), out, indent + 1);
      break;
    }
    default:
      out << "<unknown-expr>\n";
      break;
  }
}

void print_type(const Type* type, std::ostream& out, int indent) {
  if (!type) {
    indent_line(out, indent);
    out << "<null-type>\n";
    return;
  }
  indent_line(out, indent);
  switch (type->kind) {
    case AstKind::NamedType: {
      const auto* t = static_cast<const NamedType*>(type);
      out << "NamedType(name=" << t->name << ")\n";
      break;
    }
    case AstKind::ArrayType: {
      const auto* t = static_cast<const ArrayType*>(type);
      out << "ArrayType\n";
      if (t->size) {
        print_expr(t->size.get(), out, indent + 1);
      } else {
        indent_line(out, indent + 1);
        out << "<unsized>\n";
      }
      print_type(t->element.get(), out, indent + 1);
      break;
    }
    case AstKind::FunctionType: {
      const auto* t = static_cast<const FunctionType*>(type);
      out << "FunctionType\n";
      print_type(t->return_type.get(), out, indent + 1);
      for (const auto& p : t->params) {
        print_decl(p.get(), out, indent + 1);
      }
      break;
    }
    default:
      out << "<unknown-type>\n";
      break;
  }
}

void print_decl(const Decl* decl, std::ostream& out, int indent) {
  if (!decl) {
    indent_line(out, indent);
    out << "<null-decl>\n";
    return;
  }
  indent_line(out, indent);
  switch (decl->kind) {
    case AstKind::ParamDecl: {
      const auto* d = static_cast<const ParamDecl*>(decl);
      out << "ParamDecl(name='" << d->name << "')\n";
      print_type(d->type.get(), out, indent + 1);
      break;
    }
    case AstKind::VarDecl: {
      const auto* d = static_cast<const VarDecl*>(decl);
      out << "VarDecl(name='" << d->name << "', loc=" << d->location.line << ":"
          << d->location.column << ")\n";
      print_type(d->type.get(), out, indent + 1);
      if (d->initializer) {
        print_expr(d->initializer.get(), out, indent + 1);
      }
      break;
    }
    case AstKind::FuncDecl: {
      const auto* d = static_cast<const FuncDecl*>(decl);
      out << "FuncDecl(name='" << d->name << "', loc=" << d->location.line << ":"
          << d->location.column << ")\n";
      print_type(d->return_type.get(), out, indent + 1);
      for (const auto& p : d->params) {
        print_decl(p.get(), out, indent + 1);
      }
      if (d->body) {
        print_stmt(d->body.get(), out, indent + 1);
      } else {
        indent_line(out, indent + 1);
        out << "<prototype>\n";
      }
      break;
    }
    default:
      out << "<unknown-decl>\n";
      break;
  }
}

void print_stmt(const Stmt* stmt, std::ostream& out, int indent) {
  if (!stmt) {
    indent_line(out, indent);
    out << "<null-stmt>\n";
    return;
  }
  indent_line(out, indent);
  switch (stmt->kind) {
    case AstKind::ExpressionStmt: {
      const auto* s = static_cast<const ExpressionStmt*>(stmt);
      out << "ExpressionStmt\n";
      print_expr(s->expression.get(), out, indent + 1);
      break;
    }
    case AstKind::BlockStmt: {
      const auto* s = static_cast<const BlockStmt*>(stmt);
      out << "BlockStmt\n";
      for (const auto& st : s->statements) {
        print_stmt(st.get(), out, indent + 1);
      }
      break;
    }
    case AstKind::IfStmt: {
      const auto* s = static_cast<const IfStmt*>(stmt);
      out << "IfStmt\n";
      print_expr(s->condition.get(), out, indent + 1);
      print_stmt(s->then_branch.get(), out, indent + 1);
      if (s->else_branch) {
        print_stmt(s->else_branch.get(), out, indent + 1);
      }
      break;
    }
    case AstKind::ForStmt: {
      const auto* s = static_cast<const ForStmt*>(stmt);
      out << "ForStmt\n";
      print_expr(s->init.get(), out, indent + 1);
      print_expr(s->condition.get(), out, indent + 1);
      print_expr(s->increment.get(), out, indent + 1);
      print_stmt(s->body.get(), out, indent + 1);
      break;
    }
    case AstKind::WhileStmt: {
      const auto* s = static_cast<const WhileStmt*>(stmt);
      out << "WhileStmt\n";
      print_expr(s->condition.get(), out, indent + 1);
      print_stmt(s->body.get(), out, indent + 1);
      break;
    }
    case AstKind::ReturnStmt: {
      const auto* s = static_cast<const ReturnStmt*>(stmt);
      out << "ReturnStmt\n";
      if (s->value) {
        print_expr(s->value.get(), out, indent + 1);
      }
      break;
    }
    case AstKind::PrintStmt: {
      const auto* s = static_cast<const PrintStmt*>(stmt);
      out << "PrintStmt\n";
      for (const auto& a : s->arguments) {
        print_expr(a.get(), out, indent + 1);
      }
      break;
    }
    case AstKind::DeclStmt: {
      const auto* s = static_cast<const DeclStmt*>(stmt);
      out << "DeclStmt\n";
      print_decl(s->declaration.get(), out, indent + 1);
      break;
    }
    default:
      out << "<unknown-stmt>\n";
      break;
  }
}

}  // namespace

std::string binary_op_to_string(BinaryOp op) {
  switch (op) {
    case BinaryOp::Add: return "+";
    case BinaryOp::Sub: return "-";
    case BinaryOp::Mul: return "*";
    case BinaryOp::Div: return "/";
    case BinaryOp::Mod: return "%";
    case BinaryOp::Pow: return "^";
    case BinaryOp::Eq: return "==";
    case BinaryOp::Neq: return "!=";
    case BinaryOp::Lt: return "<";
    case BinaryOp::Le: return "<=";
    case BinaryOp::Gt: return ">";
    case BinaryOp::Ge: return ">=";
    case BinaryOp::And: return "&&";
    case BinaryOp::Or: return "||";
  }
  return "?";
}

std::string unary_op_to_string(UnaryOp op) {
  switch (op) {
    case UnaryOp::Negate: return "-";
    case UnaryOp::Not: return "!";
  }
  return "?";
}

void print_ast(const AstNode& node, std::ostream& out, int indent) {
  if (node.kind == AstKind::Program) {
    const auto& program = static_cast<const Program&>(node);
    indent_line(out, indent);
    out << "Program\n";
    for (const auto& decl : program.declarations) {
      print_decl(decl.get(), out, indent + 1);
    }
    return;
  }
  // Fallback for arbitrary nodes.
  indent_line(out, indent);
  out << "AstNode(kind=" << static_cast<int>(node.kind) << ")\n";
}

}  // namespace bminor
