#pragma once

#include "bminor/location.hpp"

#include <ostream>
#include <string>
#include <vector>

namespace bminor {

enum class DiagnosticSeverity { Note, Warning, Error };

struct Diagnostic {
  DiagnosticSeverity severity = DiagnosticSeverity::Error;
  SourceLocation location;
  std::string message;
};

class Diagnostics {
 public:
  void error(const SourceLocation& loc, const std::string& message);
  void warning(const SourceLocation& loc, const std::string& message);
  void note(const SourceLocation& loc, const std::string& message);

  bool has_errors() const { return error_count_ > 0; }
  std::size_t error_count() const { return error_count_; }
  const std::vector<Diagnostic>& items() const { return items_; }

  void print(std::ostream& out) const;
  void clear();

 private:
  void emit(DiagnosticSeverity severity, const SourceLocation& loc,
            const std::string& message);

  std::vector<Diagnostic> items_;
  std::size_t error_count_ = 0;
};

}  // namespace bminor
