// ============================================================================
// test_text.cpp
// Programmer: Michael Soto
// Date: November 18, 2026
// Version: 2.0.0
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
//
// Intent:
//   Test the text helpers that clean every value read from a file or typed at the menu.
//
// Decision:
//   Each test names the input case it covers, including the Windows line ending that CS 300
//   handled inside trim, so a later change cannot quietly drop that case.
// ============================================================================
#include "doctest.h"
#include "planner/text.hpp"

using planner::toUpper;
using planner::trim;

TEST_CASE("trim removes spaces, tabs and line endings from both ends") {
    CHECK(trim("  CSCI100  ") == "CSCI100");
    CHECK(trim("\tData Structures\r\n") == "Data Structures");
    CHECK(trim("CSCI101\r") == "CSCI101");  // Windows line ending on the last field
    CHECK(trim("inner  space") == "inner  space");
}

TEST_CASE("trim returns an empty string for empty or all-whitespace input") {
    CHECK(trim("").empty());
    CHECK(trim(" \t\r\n ").empty());
}

TEST_CASE("toUpper changes ASCII letters only") {
    CHECK(toUpper("csci400") == "CSCI400");
    CHECK(toUpper("MaTh201") == "MATH201");
    CHECK(toUpper("123-,") == "123-,");
    CHECK(toUpper("caf\xC3\xA9") == "CAF\xC3\xA9");  // UTF-8 bytes pass through unchanged
}
