#include "bminor/ast.hpp"
#include "bminor/diagnostics.hpp"
#include "bminor/highlighter.hpp"
#include "bminor/lexer.hpp"
#include "bminor/parser.hpp"
#include "bminor/token.hpp"

#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

void print_usage(const char* argv0) {
  std::cerr
      << "B-Minor Phase 1 frontend\n\n"
      << "Usage:\n"
      << "  " << argv0 << " --scan <file.bminor>\n"
      << "  " << argv0 << " --parse <file.bminor>\n"
      << "  " << argv0 << " --ast <file.bminor>\n"
      << "  " << argv0 << " --highlight-ansi <file.bminor>\n"
      << "  " << argv0 << " --highlight-html <file.bminor> [out.html]\n"
      << "  " << argv0 << " --help\n";
}

std::string read_file(const std::string& path) {
  std::ifstream in(path);
  if (!in) {
    throw std::runtime_error("cannot open file: " + path);
  }
  std::ostringstream buffer;
  buffer << in.rdbuf();
  return buffer.str();
}

std::vector<bminor::Token> non_trivia(const std::vector<bminor::Token>& tokens) {
  std::vector<bminor::Token> out;
  for (const auto& token : tokens) {
    if (!token.is_trivia()) {
      out.push_back(token);
    }
  }
  return out;
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 2) {
    print_usage(argv[0]);
    return 1;
  }

  const std::string mode = argv[1];
  if (mode == "--help" || mode == "-h") {
    print_usage(argv[0]);
    return 0;
  }

  if (argc < 3) {
    print_usage(argv[0]);
    return 1;
  }

  const std::string path = argv[2];
  std::string source;
  try {
    source = read_file(path);
  } catch (const std::exception& ex) {
    std::cerr << ex.what() << '\n';
    return 1;
  }

  bminor::Diagnostics diagnostics;
  bminor::Lexer lexer(path, source, diagnostics);
  auto tokens_with_trivia = lexer.tokenize(true);
  auto tokens = non_trivia(tokens_with_trivia);

  if (mode == "--scan") {
    for (const auto& token : tokens) {
      if (token.kind == bminor::TokenKind::EndOfFile) {
        std::cout << "EOF\n";
        break;
      }
      std::cout << token.location.line << ":" << token.location.column << "  "
                << bminor::token_to_string(token) << '\n';
    }
    diagnostics.print(std::cerr);
    return diagnostics.has_errors() ? 1 : 0;
  }

  bminor::Parser parser(tokens, diagnostics);
  auto program = parser.parse_program();

  if (mode == "--parse") {
    diagnostics.print(std::cerr);
    if (diagnostics.has_errors()) {
      std::cout << "parse failed\n";
      return 1;
    }
    std::cout << "parse successful\n";
    return 0;
  }

  if (mode == "--ast") {
    if (program) {
      bminor::print_ast(*program, std::cout);
    }
    diagnostics.print(std::cerr);
    return diagnostics.has_errors() ? 1 : 0;
  }

  bminor::SyntaxHighlighter highlighter;
  auto spans =
      highlighter.analyze(source, tokens_with_trivia, program.get());

  if (mode == "--highlight-ansi") {
    std::cout << highlighter.to_ansi(source, spans);
    diagnostics.print(std::cerr);
    return diagnostics.has_errors() ? 1 : 0;
  }

  if (mode == "--highlight-html") {
    const std::string html = highlighter.to_html(source, spans, path);
    if (argc >= 4) {
      std::ofstream out(argv[3]);
      if (!out) {
        std::cerr << "cannot write output file: " << argv[3] << '\n';
        return 1;
      }
      out << html;
    } else {
      std::cout << html;
    }
    diagnostics.print(std::cerr);
    return diagnostics.has_errors() ? 1 : 0;
  }

  print_usage(argv[0]);
  return 1;
}
