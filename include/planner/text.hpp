// ============================================================================
// text.hpp
// Programmer: Michael Soto
// Date: November 18, 2026
// Version: 2.0.0
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
// Origin: the trim and toUpper helpers in ProjectTwo.cpp (CS 300 Project Two, June 2026).
//
// Intent:
//   Small text helpers used while reading the catalog and while reading what the advisor
//   types at the menu.
//
// Decision:
//   The helpers take std::string_view, so callers can pass a slice of a larger buffer
//   without copying it first, and they return a new std::string because every caller keeps
//   the cleaned value.
// ============================================================================
#pragma once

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

}  // namespace planner
