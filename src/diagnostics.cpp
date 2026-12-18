#include "bminor/diagnostics.hpp"

#include <iostream>

namespace bminor {

void Diagnostics::emit(DiagnosticSeverity severity, const SourceLocation& loc,
                       const std::string& message) {
  items_.push_back(Diagnostic{severity, loc, message});
  if (severity == DiagnosticSeverity::Error) {
    ++error_count_;
  }
}

void Diagnostics::error(const SourceLocation& loc, const std::string& message) {
  emit(DiagnosticSeverity::Error, loc, message);
}

void Diagnostics::warning(const SourceLocation& loc, const std::string& message) {
  emit(DiagnosticSeverity::Warning, loc, message);
}

void Diagnostics::note(const SourceLocation& loc, const std::string& message) {
  emit(DiagnosticSeverity::Note, loc, message);
}

void Diagnostics::clear() {
  items_.clear();
  error_count_ = 0;
}

void Diagnostics::print(std::ostream& out) const {
  for (const auto& d : items_) {
    const char* label = "error";
    if (d.severity == DiagnosticSeverity::Warning) {
      label = "warning";
    } else if (d.severity == DiagnosticSeverity::Note) {
      label = "note";
    }
    out << d.location.to_string() << ": " << label << ": " << d.message << '\n';
  }
}

}  // namespace bminor
