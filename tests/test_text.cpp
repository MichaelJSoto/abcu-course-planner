// ============================================================================
// test_text.cpp
// Programmer: Michael Soto
// Date: November 18, 2026
// Version: 2.1.0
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

TEST_CASE("isCourseNumber accepts 2 to 4 letters followed by 3 digits") {
    for (const char* good : {"CSCI300", "MATH201", "CS499", "ENG190"}) {
        CHECK(planner::isCourseNumber(good));
    }
    for (const char* bad : {"", "CSCI30", "CSCI3000", "C300", "CSCIX300", "csci300", "300CSCI",
                            "CS 499", "CSCI30A", ", Mystery"}) {
        CHECK_FALSE(planner::isCourseNumber(bad));
    }
}

TEST_CASE("describeUnsafeText passes ordinary titles, including accented UTF-8") {
    CHECK_FALSE(planner::describeUnsafeText("Software Design, Testing, and Security"));
    CHECK_FALSE(planner::describeUnsafeText("Caf\xC3\xA9 Systems \xE2\x80\x99 101"));
    CHECK_FALSE(planner::describeUnsafeText("Emoji \xF0\x9F\x93\x9A ok"));
    CHECK_FALSE(planner::describeUnsafeText(""));
}

TEST_CASE("describeUnsafeText refuses terminal escapes and other control characters") {
    const std::string control = "contains a control character";
    CHECK(planner::describeUnsafeText("Data \x1B[31mStructures") == control);  // ANSI color
    CHECK(planner::describeUnsafeText("Line\nbreak") == control);
    CHECK(planner::describeUnsafeText("Tab\there") == control);
    CHECK(planner::describeUnsafeText("Delete\x7F") == control);
    CHECK(planner::describeUnsafeText("C1 \xC2\x9B"
                                      "31m") == control);  // CSI as one code point
}

TEST_CASE("describeUnsafeText refuses malformed UTF-8 and direction overrides") {
    const std::string notUtf8 = "is not valid UTF-8 text";
    CHECK(planner::describeUnsafeText("\xFF") == notUtf8);
    CHECK(planner::describeUnsafeText("\x80") == notUtf8);          // stray continuation byte
    CHECK(planner::describeUnsafeText("\xC3") == notUtf8);          // cut off
    CHECK(planner::describeUnsafeText("\xC0\xAF") == notUtf8);      // overlong "/"
    CHECK(planner::describeUnsafeText("\xED\xA0\x80") == notUtf8);  // surrogate
    CHECK(planner::describeUnsafeText("Name \xE2\x80\xAE"
                                      "txt.exe") ==
          "contains a text-direction control character");  // U+202E right-to-left override
}
