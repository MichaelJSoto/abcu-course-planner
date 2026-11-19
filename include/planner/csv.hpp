// ============================================================================
// csv.hpp
// Programmer: Michael Soto
// Date: November 18, 2026
// Version: 2.4.1
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
// Origin: replaces splitOnComma in ProjectTwo.cpp (CS 300 Project Two, June 2026).
//
// Intent:
//   Split catalog text into records and fields the way RFC 4180 defines CSV, so a title
//   such as "Software Design, Testing, and Security" stays one field.
//
// Decision:
//   The parser is a four-state machine that reads each byte once, so it runs in O(n) for n
//   bytes. The CS 300 version split on every comma, which turned a quoted title into fake
//   prerequisites (code review finding A9). Malformed quoting is refused with a line number
//   instead of being guessed at, because a guess can silently change which course requires
//   which. Spaces next to a quoted field are tolerated, since hand-edited files often have
//   them. Every record also has a byte limit and a field limit, so one damaged line cannot
//   make the program read without bound.
// ============================================================================
#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace planner {

/// One CSV record: its fields exactly as written (quotes removed, nothing trimmed).
struct CsvRecord {
    /// The record's values in file order, with quotes removed and nothing trimmed.
    std::vector<std::string> fields;
    std::size_t line = 0;  ///< Line where the record starts (1-based).
};

/// Why parsing stopped, and on which line.
struct CsvIssue {
    /// Line where the problem was found (1-based).
    std::size_t line = 0;
    /// What is wrong, phrased to follow "line N", for example "has text after a closing quote".
    std::string message;
};

/// Bounds that keep one damaged or hostile record from growing without limit.
struct CsvLimits {
    std::size_t maxRecordBytes = 4096;  ///< Longest record accepted, quotes and newlines included.
    std::size_t maxFields = 64;         ///< Most fields accepted in one record.
};

/// Every record read before the end of the text or before the first error.
struct CsvResult {
    std::vector<CsvRecord> records;
    std::optional<CsvIssue> error;  ///< Set when the text is not valid CSV; parsing stops there.
};

/// Parses RFC 4180 CSV text in one pass.
///
/// Accepts LF, CRLF and CR line endings, a UTF-8 byte order mark, quoted fields with commas,
/// doubled quotes ("") and line breaks inside them, and spaces or tabs around a quoted
/// field. Completely empty lines produce no record. A quote inside an unquoted field, text
/// after a closing quote, an unclosed quote, or a record over the limits is an error.
CsvResult parseCsv(std::string_view text, const CsvLimits& limits = {});

}  // namespace planner
