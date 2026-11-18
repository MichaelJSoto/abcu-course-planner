// ============================================================================
// text.hpp
// Programmer: Michael Soto
// Date: November 18, 2026
// Version: 2.1.0
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
// Origin: the trim and toUpper helpers in ProjectTwo.cpp (CS 300 Project Two, June 2026).
//
// Intent:
//   Small text helpers used while reading the catalog and while reading what the advisor
//   types at the menu, including the checks that decide whether text is safe to store and
//   print.
//
// Decision:
//   The helpers take std::string_view, so callers can pass a slice of a larger buffer
//   without copying it first. The safety check rejects control characters instead of
//   stripping them: a title with an escape sequence in it is a damaged or hostile file, and
//   printing it could recolor, move or rewrite the advisor's terminal (CWE-150), so the
//   advisor should see the line number and fix the file rather than get a quietly altered
//   title.
// ============================================================================
#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace planner {

/// Removes leading and trailing spaces, tabs, carriage returns and line feeds.
///
/// The set includes '\r' so Windows line endings never leave a stray character on the last
/// field of a line (the CS 300 reason, still true).
std::string trim(std::string_view text);

/// Returns an uppercase copy of ASCII letters; other bytes are unchanged.
///
/// Course numbers are stored in uppercase, so normalizing both the file and the advisor's
/// input makes every lookup case-insensitive ("csci400" still finds CSCI400).
std::string toUpper(std::string_view text);

/// True for a course number of 2 to 4 uppercase letters followed by exactly 3 digits,
/// such as CSCI300 or MATH201.
bool isCourseNumber(std::string_view text);

/// Describes why text is unsafe to store and print, or returns nullopt when it is safe.
///
/// Unsafe means: not valid UTF-8 (including overlong forms and surrogates), a C0 or C1
/// control character (escape, carriage return, line feed, tab, CSI and the rest), or a
/// Unicode text-direction override that can make printed text read differently from the
/// bytes underneath. The result completes a sentence, for example "contains a control
/// character".
std::optional<std::string> describeUnsafeText(std::string_view text);

}  // namespace planner
