#include "bminor/highlighter.hpp"

#include <algorithm>
#include <sstream>

namespace bminor {
namespace {

std::string html_escape(const std::string& text) {
  std::string out;
  out.reserve(text.size());
  for (char c : text) {
    switch (c) {
      case '&': out += "&amp;"; break;
      case '<': out += "&lt;"; break;
      case '>': out += "&gt;"; break;
      case '"': out += "&quot;"; break;
      default: out.push_back(c); break;
    }
  }
  return out;
}

bool spans_overlap_prefer(const HighlightSpan& a, const HighlightSpan& b) {
  return !(a.end <= b.begin || b.end <= a.begin);
}

}  // namespace

const char* highlight_css_class(HighlightCategory category) {
  switch (category) {
    case HighlightCategory::Keyword: return "kw";
    case HighlightCategory::TypeName: return "type";
    case HighlightCategory::Variable: return "var";
    case HighlightCategory::FunctionName: return "fn";
    case HighlightCategory::IntegerLiteral: return "int";
    case HighlightCategory::BooleanLiteral: return "bool";
    case HighlightCategory::StringLiteral: return "str";
    case HighlightCategory::CharLiteral: return "chr";
    case HighlightCategory::Operator: return "op";
    case HighlightCategory::Comment: return "cmt";
    case HighlightCategory::Error: return "err";
    case HighlightCategory::Default: return "txt";
  }
  return "txt";
}

const char* ansi_code_for(HighlightCategory category) {
  // Suggested palette from the project brief.
  switch (category) {
    case HighlightCategory::Keyword: return "\x1b[34;1m";      // bold blue
    case HighlightCategory::TypeName: return "\x1b[36m";       // cyan/teal
    case HighlightCategory::Variable: return "\x1b[0m";        // default
    case HighlightCategory::FunctionName: return "\x1b[33;1m"; // gold/yellow
    case HighlightCategory::IntegerLiteral: return "\x1b[38;5;208m";  // orange
    case HighlightCategory::BooleanLiteral: return "\x1b[38;5;208m";
    case HighlightCategory::StringLiteral: return "\x1b[32m";  // green
    case HighlightCategory::CharLiteral: return "\x1b[32m";
    case HighlightCategory::Operator: return "\x1b[90m";      // light gray
    case HighlightCategory::Comment: return "\x1b[90;3m";     // dim italic
    case HighlightCategory::Error: return "\x1b[31;4m";       // red underline
    case HighlightCategory::Default: return "\x1b[0m";
  }
  return "\x1b[0m";
}

HighlightCategory SyntaxHighlighter::category_for_token(
    const Token& token) const {
  if (token.kind == TokenKind::Invalid) {
    return HighlightCategory::Error;
  }
  if (token.kind == TokenKind::Comment) {
    return HighlightCategory::Comment;
  }
  if (token.is_type_keyword()) {
    return HighlightCategory::TypeName;
  }
  if (token.is_keyword()) {
    // true/false are boolean literals visually.
    if (token.kind == TokenKind::KwTrue || token.kind == TokenKind::KwFalse) {
      return HighlightCategory::BooleanLiteral;
    }
    return HighlightCategory::Keyword;
  }
  switch (token.kind) {
    case TokenKind::Identifier:
      return HighlightCategory::Variable;
    case TokenKind::IntegerLiteral:
      return HighlightCategory::IntegerLiteral;
    case TokenKind::StringLiteral:
      return HighlightCategory::StringLiteral;
    case TokenKind::CharLiteral:
      return HighlightCategory::CharLiteral;
    case TokenKind::Whitespace:
    case TokenKind::EndOfFile:
      return HighlightCategory::Default;
    default:
      return HighlightCategory::Operator;
  }
}

void SyntaxHighlighter::collect_ast_overrides(
    const AstNode* node, std::vector<HighlightSpan>& spans) const {
  if (!node) {
    return;
  }

  auto add_ident = [&](const IdentifierExpr* id) {
    if (!id) {
      return;
    }
    HighlightSpan span;
    span.begin = id->location.offset;
    span.end = id->location.offset + id->name.size();
    span.category = id->is_function_name ? HighlightCategory::FunctionName
                                         : HighlightCategory::Variable;
    spans.push_back(span);
  };

  switch (node->kind) {
    case AstKind::Program: {
      const auto* p = static_cast<const Program*>(node);
      for (const auto& d : p->declarations) {
        collect_ast_overrides(d.get(), spans);
      }
      break;
    }
    case AstKind::FuncDecl: {
      const auto* d = static_cast<const FuncDecl*>(node);
      HighlightSpan span;
      span.begin = d->location.offset;
      span.end = d->location.offset + d->name.size();
      span.category = HighlightCategory::FunctionName;
      spans.push_back(span);
      collect_ast_overrides(d->return_type.get(), spans);
      for (const auto& p : d->params) {
        collect_ast_overrides(p.get(), spans);
      }
      collect_ast_overrides(d->body.get(), spans);
      break;
    }
    case AstKind::VarDecl: {
      const auto* d = static_cast<const VarDecl*>(node);
      HighlightSpan span;
      span.begin = d->location.offset;
      span.end = d->location.offset + d->name.size();
      span.category = HighlightCategory::Variable;
      spans.push_back(span);
      collect_ast_overrides(d->type.get(), spans);
      collect_ast_overrides(d->initializer.get(), spans);
      break;
    }
    case AstKind::ParamDecl: {
      const auto* d = static_cast<const ParamDecl*>(node);
      HighlightSpan span;
      span.begin = d->location.offset;
      span.end = d->location.offset + d->name.size();
      span.category = HighlightCategory::Variable;
      spans.push_back(span);
      collect_ast_overrides(d->type.get(), spans);
      break;
    }
    case AstKind::NamedType:
    case AstKind::ArrayType:
    case AstKind::FunctionType: {
      if (node->kind == AstKind::ArrayType) {
        const auto* t = static_cast<const ArrayType*>(node);
        collect_ast_overrides(t->size.get(), spans);
        collect_ast_overrides(t->element.get(), spans);
      } else if (node->kind == AstKind::FunctionType) {
        const auto* t = static_cast<const FunctionType*>(node);
        collect_ast_overrides(t->return_type.get(), spans);
        for (const auto& p : t->params) {
          collect_ast_overrides(p.get(), spans);
        }
      }
      break;
    }
    case AstKind::IdentifierExpr:
      add_ident(static_cast<const IdentifierExpr*>(node));
      break;
    case AstKind::UnaryExpr: {
      const auto* e = static_cast<const UnaryExpr*>(node);
      collect_ast_overrides(e->operand.get(), spans);
      break;
    }
    case AstKind::BinaryExpr: {
      const auto* e = static_cast<const BinaryExpr*>(node);
      collect_ast_overrides(e->left.get(), spans);
      collect_ast_overrides(e->right.get(), spans);
      break;
    }
    case AstKind::AssignmentExpr: {
      const auto* e = static_cast<const AssignmentExpr*>(node);
      collect_ast_overrides(e->target.get(), spans);
      collect_ast_overrides(e->value.get(), spans);
      break;
    }
    case AstKind::CallExpr: {
      const auto* e = static_cast<const CallExpr*>(node);
      collect_ast_overrides(e->callee.get(), spans);
      for (const auto& a : e->args) {
        collect_ast_overrides(a.get(), spans);
      }
      break;
    }
    case AstKind::IndexExpr: {
      const auto* e = static_cast<const IndexExpr*>(node);
      collect_ast_overrides(e->array.get(), spans);
      collect_ast_overrides(e->index.get(), spans);
      break;
    }
    case AstKind::TernaryExpr: {
      const auto* e = static_cast<const TernaryExpr*>(node);
      collect_ast_overrides(e->condition.get(), spans);
      collect_ast_overrides(e->then_expr.get(), spans);
      collect_ast_overrides(e->else_expr.get(), spans);
      break;
    }
    case AstKind::ArrayLiteralExpr: {
      const auto* e = static_cast<const ArrayLiteralExpr*>(node);
      for (const auto& el : e->elements) {
        collect_ast_overrides(el.get(), spans);
      }
      break;
    }
    case AstKind::PostfixExpr: {
      const auto* e = static_cast<const PostfixExpr*>(node);
      collect_ast_overrides(e->operand.get(), spans);
      break;
    }
    case AstKind::ExpressionStmt: {
      const auto* s = static_cast<const ExpressionStmt*>(node);
      collect_ast_overrides(s->expression.get(), spans);
      break;
    }
    case AstKind::BlockStmt: {
      const auto* s = static_cast<const BlockStmt*>(node);
      for (const auto& st : s->statements) {
        collect_ast_overrides(st.get(), spans);
      }
      break;
    }
    case AstKind::IfStmt: {
      const auto* s = static_cast<const IfStmt*>(node);
      collect_ast_overrides(s->condition.get(), spans);
      collect_ast_overrides(s->then_branch.get(), spans);
      collect_ast_overrides(s->else_branch.get(), spans);
      break;
    }
    case AstKind::ForStmt: {
      const auto* s = static_cast<const ForStmt*>(node);
      collect_ast_overrides(s->init.get(), spans);
      collect_ast_overrides(s->condition.get(), spans);
      collect_ast_overrides(s->increment.get(), spans);
      collect_ast_overrides(s->body.get(), spans);
      break;
    }
    case AstKind::WhileStmt: {
      const auto* s = static_cast<const WhileStmt*>(node);
      collect_ast_overrides(s->condition.get(), spans);
      collect_ast_overrides(s->body.get(), spans);
      break;
    }
    case AstKind::ReturnStmt: {
      const auto* s = static_cast<const ReturnStmt*>(node);
      collect_ast_overrides(s->value.get(), spans);
      break;
    }
    case AstKind::PrintStmt: {
      const auto* s = static_cast<const PrintStmt*>(node);
      for (const auto& a : s->arguments) {
        collect_ast_overrides(a.get(), spans);
      }
      break;
    }
    case AstKind::DeclStmt: {
      const auto* s = static_cast<const DeclStmt*>(node);
      collect_ast_overrides(s->declaration.get(), spans);
      break;
    }
    default:
      break;
  }
}

std::vector<HighlightSpan> SyntaxHighlighter::analyze(
    const std::string& source, const std::vector<Token>& tokens_with_trivia,
    const Program* program) const {
  std::vector<HighlightSpan> spans;
  spans.reserve(tokens_with_trivia.size());

  for (const Token& token : tokens_with_trivia) {
    if (token.kind == TokenKind::EndOfFile ||
        token.kind == TokenKind::Whitespace) {
      continue;
    }
    HighlightSpan span;
    span.begin = token.span.begin.offset;
    span.end = token.span.end.offset;
    if (span.end < span.begin) {
      span.end = span.begin;
    }
    if (span.end > source.size()) {
      span.end = source.size();
    }
    span.category = category_for_token(token);
    spans.push_back(span);
  }

  std::vector<HighlightSpan> overrides;
  collect_ast_overrides(program, overrides);

  // AST overrides win for overlapping identifier spans.
  for (const HighlightSpan& over : overrides) {
    spans.erase(std::remove_if(spans.begin(), spans.end(),
                               [&](const HighlightSpan& existing) {
                                 return spans_overlap_prefer(existing, over) &&
                                        (existing.category ==
                                             HighlightCategory::Variable ||
                                         existing.category ==
                                             HighlightCategory::FunctionName);
                               }),
                spans.end());
    spans.push_back(over);
  }

  std::sort(spans.begin(), spans.end(),
            [](const HighlightSpan& a, const HighlightSpan& b) {
              if (a.begin != b.begin) {
                return a.begin < b.begin;
              }
              return a.end < b.end;
            });
  return spans;
}

std::string SyntaxHighlighter::to_ansi(
    const std::string& source, const std::vector<HighlightSpan>& spans) const {
  std::ostringstream out;
  std::size_t cursor = 0;
  for (const HighlightSpan& span : spans) {
    if (span.begin > source.size() || span.end > source.size() ||
        span.begin < cursor) {
      continue;
    }
    if (span.begin > cursor) {
      out << source.substr(cursor, span.begin - cursor);
    }
    out << ansi_code_for(span.category);
    out << source.substr(span.begin, span.end - span.begin);
    out << "\x1b[0m";
    cursor = span.end;
  }
  if (cursor < source.size()) {
    out << source.substr(cursor);
  }
  return out.str();
}

std::string SyntaxHighlighter::to_html(
    const std::string& source, const std::vector<HighlightSpan>& spans,
    const std::string& title) const {
  std::ostringstream out;
  out << "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n"
      << "<meta charset=\"utf-8\">\n"
      << "<title>" << html_escape(title) << "</title>\n"
      << "<style>\n"
      << "body{background:#1e1e1e;color:#d4d4d4;font-family:ui-monospace,"
         "SFMono-Regular,Menlo,Consolas,monospace;margin:2rem;}\n"
      << "pre{white-space:pre-wrap;font-size:14px;line-height:1.5;}\n"
      << ".kw{color:#569cd6;font-weight:700;}\n"
      << ".type{color:#4ec9b0;}\n"
      << ".var{color:#d4d4d4;}\n"
      << ".fn{color:#dcdcaa;font-weight:700;}\n"
      << ".int,.bool{color:#ce9178;}\n"
      << ".str,.chr{color:#6a9955;}\n"
      << ".op{color:#c8c8c8;}\n"
      << ".cmt{color:#6a9955;font-style:italic;opacity:0.85;}\n"
      << ".err{color:#f44747;text-decoration:underline;}\n"
      << ".txt{color:#d4d4d4;}\n"
      << "</style>\n</head>\n<body>\n<pre>";

  std::size_t cursor = 0;
  for (const HighlightSpan& span : spans) {
    if (span.begin > source.size() || span.end > source.size() ||
        span.begin < cursor) {
      continue;
    }
    if (span.begin > cursor) {
      out << html_escape(source.substr(cursor, span.begin - cursor));
    }
    out << "<span class=\"" << highlight_css_class(span.category) << "\">"
        << html_escape(source.substr(span.begin, span.end - span.begin))
        << "</span>";
    cursor = span.end;
  }
  if (cursor < source.size()) {
    out << html_escape(source.substr(cursor));
  }

  out << "</pre>\n</body>\n</html>\n";
  return out.str();
}

}  // namespace bminor
