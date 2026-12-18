#include "bminor/token.hpp"

#include <unordered_map>

namespace bminor {

bool Token::is_keyword() const {
  switch (kind) {
    case TokenKind::KwArray:
    case TokenKind::KwBoolean:
    case TokenKind::KwChar:
    case TokenKind::KwElse:
    case TokenKind::KwFalse:
    case TokenKind::KwFor:
    case TokenKind::KwFunction:
    case TokenKind::KwIf:
    case TokenKind::KwInteger:
    case TokenKind::KwPrint:
    case TokenKind::KwReturn:
    case TokenKind::KwString:
    case TokenKind::KwTrue:
    case TokenKind::KwVoid:
    case TokenKind::KwWhile:
    case TokenKind::KwAuto:
      return true;
    default:
      return false;
  }
}

bool Token::is_type_keyword() const {
  switch (kind) {
    case TokenKind::KwInteger:
    case TokenKind::KwBoolean:
    case TokenKind::KwChar:
    case TokenKind::KwString:
    case TokenKind::KwVoid:
    case TokenKind::KwArray:
    case TokenKind::KwAuto:
    case TokenKind::KwFunction:
      return true;
    default:
      return false;
  }
}

bool Token::is_trivia() const {
  return kind == TokenKind::Comment || kind == TokenKind::Whitespace;
}

const char* token_kind_name(TokenKind kind) {
  switch (kind) {
    case TokenKind::KwArray: return "KW(array)";
    case TokenKind::KwBoolean: return "KW(boolean)";
    case TokenKind::KwChar: return "KW(char)";
    case TokenKind::KwElse: return "KW(else)";
    case TokenKind::KwFalse: return "KW(false)";
    case TokenKind::KwFor: return "KW(for)";
    case TokenKind::KwFunction: return "KW(function)";
    case TokenKind::KwIf: return "KW(if)";
    case TokenKind::KwInteger: return "KW(integer)";
    case TokenKind::KwPrint: return "KW(print)";
    case TokenKind::KwReturn: return "KW(return)";
    case TokenKind::KwString: return "KW(string)";
    case TokenKind::KwTrue: return "KW(true)";
    case TokenKind::KwVoid: return "KW(void)";
    case TokenKind::KwWhile: return "KW(while)";
    case TokenKind::KwAuto: return "KW(auto)";
    case TokenKind::Identifier: return "IDENT";
    case TokenKind::IntegerLiteral: return "INT";
    case TokenKind::StringLiteral: return "STRING";
    case TokenKind::CharLiteral: return "CHAR";
    case TokenKind::Plus: return "OP(+)";
    case TokenKind::Minus: return "OP(-)";
    case TokenKind::Star: return "OP(*)";
    case TokenKind::Slash: return "OP(/)";
    case TokenKind::Percent: return "OP(%)";
    case TokenKind::Caret: return "OP(^)";
    case TokenKind::Bang: return "OP(!)";
    case TokenKind::Equal: return "ASSIGN";
    case TokenKind::EqualEqual: return "OP(==)";
    case TokenKind::BangEqual: return "OP(!=)";
    case TokenKind::Less: return "OP(<)";
    case TokenKind::LessEqual: return "OP(<=)";
    case TokenKind::Greater: return "OP(>)";
    case TokenKind::GreaterEqual: return "OP(>=)";
    case TokenKind::AmpAmp: return "OP(&&)";
    case TokenKind::PipePipe: return "OP(||)";
    case TokenKind::PlusPlus: return "OP(++)";
    case TokenKind::MinusMinus: return "OP(--)";
    case TokenKind::Question: return "OP(?)";
    case TokenKind::Colon: return "COLON";
    case TokenKind::LParen: return "LPAREN";
    case TokenKind::RParen: return "RPAREN";
    case TokenKind::LBrace: return "LBRACE";
    case TokenKind::RBrace: return "RBRACE";
    case TokenKind::LBracket: return "LBRACKET";
    case TokenKind::RBracket: return "RBRACKET";
    case TokenKind::Comma: return "COMMA";
    case TokenKind::Semicolon: return "SEMI";
    case TokenKind::Comment: return "COMMENT";
    case TokenKind::Whitespace: return "WS";
    case TokenKind::Invalid: return "INVALID";
    case TokenKind::EndOfFile: return "EOF";
  }
  return "UNKNOWN";
}

std::string token_to_string(const Token& token) {
  std::string out = token_kind_name(token.kind);
  switch (token.kind) {
    case TokenKind::Identifier:
    case TokenKind::IntegerLiteral:
    case TokenKind::StringLiteral:
    case TokenKind::CharLiteral:
    case TokenKind::Invalid:
    case TokenKind::Comment:
      out += "(" + token.lexeme + ")";
      break;
    default:
      break;
  }
  return out;
}

TokenKind keyword_kind(const std::string& text) {
  static const std::unordered_map<std::string, TokenKind> keywords = {
      {"array", TokenKind::KwArray},
      {"auto", TokenKind::KwAuto},
      {"boolean", TokenKind::KwBoolean},
      {"char", TokenKind::KwChar},
      {"else", TokenKind::KwElse},
      {"false", TokenKind::KwFalse},
      {"for", TokenKind::KwFor},
      {"function", TokenKind::KwFunction},
      {"if", TokenKind::KwIf},
      {"integer", TokenKind::KwInteger},
      {"print", TokenKind::KwPrint},
      {"return", TokenKind::KwReturn},
      {"string", TokenKind::KwString},
      {"true", TokenKind::KwTrue},
      {"void", TokenKind::KwVoid},
      {"while", TokenKind::KwWhile},
  };
  auto it = keywords.find(text);
  if (it == keywords.end()) {
    return TokenKind::Identifier;
  }
  return it->second;
}

}  // namespace bminor
