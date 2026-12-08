// ============================================================================
// csv.cpp
// Programmer: Michael Soto
// Date: November 22, 2026
// Version: 2.4.4
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
// Origin: replaces splitOnComma in ProjectTwo.cpp (CS 300 Project Two, June 2026).
//
// Intent:
//   Implement the RFC 4180 state machine declared in csv.hpp.
//
// Decision:
//   The machine works on the whole text held in memory instead of a stream, because the
//   loader already caps the file size before reading it, and a string_view makes look-ahead
//   (for CRLF and for a doubled quote) a simple index check. Each byte is visited once, so
//   the parser is O(n) in time and holds at most one record in extra memory.
// ============================================================================
#include "planner/csv.hpp"

#include <utility>

namespace planner {

namespace {

// Where the machine is inside the current field.
enum class State {
    FieldStart,  // nothing read yet for this field (leading spaces are held aside)
    Unquoted,    // inside a field that did not start with a quote
    Quoted,      // inside a quoted field: commas and line breaks are data
    AfterQuote,  // just read the closing quote; only spaces, a comma or a line break may follow
};

// The three bytes Excel puts at the start of a UTF-8 file.
constexpr std::string_view kByteOrderMark = "\xEF\xBB\xBF";

// Spaces and tabs around a field are padding, not data, unless the field is quoted.
bool isBlank(char ch) {
    return ch == ' ' || ch == '\t';
}

}  // namespace

// Splits CSV text into records with a four-state machine (see State above), one byte at
// a time, O(n). Finding A9: CS 300 split on every comma, so a quoted title such as
// "Software Design, Testing, and Security" became fake prerequisites. Here a comma inside
// quotes is data. Any malformed quoting stops the parse with its line number instead of
// guessing what was meant.
CsvResult parseCsv(std::string_view text, const CsvLimits& limits) {
    CsvResult result;
    std::size_t pos = 0;
    if (text.substr(0, kByteOrderMark.size()) == kByteOrderMark) {
        pos = kByteOrderMark.size();  // Excel adds this marker to UTF-8 files; it is not data
    }

    State state = State::FieldStart;
    std::string field;
    std::string heldSpace;  // spaces before a field; kept only if the field turns out unquoted
    std::vector<std::string> fields;
    std::size_t line = 1;        // current line, counting line breaks inside quotes too
    std::size_t recordLine = 1;  // line where the current record started
    std::size_t quoteLine = 1;   // line of the opening quote, for an unclosed-quote message
    std::size_t recordBytes = 0;

    // Records the first problem, with its line number, and returns the result as it stands.
    auto fail = [&](std::size_t at, std::string message) {
        result.error = CsvIssue{at, std::move(message)};
        return result;
    };
    // Returns false when the record now has more fields than the limit allows.
    auto finishField = [&]() {
        fields.push_back(std::move(field));
        field.clear();
        heldSpace.clear();
        return fields.size() <= limits.maxFields;
    };
    // Ends the current record; a line with nothing on it is skipped, not kept as a course.
    auto finishRecord = [&]() {
        const bool emptyLine = fields.size() == 1 && fields.front().empty();
        if (!emptyLine) {
            result.records.push_back(CsvRecord{std::move(fields), recordLine});
        }
        fields.clear();
        recordBytes = 0;
    };
    // Built once, because every place a field ends can report it.
    const std::string tooManyFields =
        "has more than " + std::to_string(limits.maxFields) + " values";

    // One pass over the text. Each case below handles one state; 'width' is 2 only for CRLF.
    while (pos < text.size()) {
        const char ch = text[pos];
        const bool isLineBreak = ch == '\n' || ch == '\r';
        // A CRLF pair is one line break, so it advances two bytes at once.
        const std::size_t width =
            (ch == '\r' && pos + 1 < text.size() && text[pos + 1] == '\n') ? 2 : 1;

        // Count the bytes in this record, so one endless line cannot exhaust memory.
        recordBytes += width;
        if (recordBytes > limits.maxRecordBytes) {
            return fail(recordLine,
                        "is longer than " + std::to_string(limits.maxRecordBytes) + " bytes");
        }

        switch (state) {
            // A new field: its first byte decides which kind of field it is.
            case State::FieldStart:
                if (ch == '"') {
                    heldSpace.clear();  // spaces before an opening quote are not data
                    quoteLine = line;
                    state = State::Quoted;
                } else if (isBlank(ch)) {
                    heldSpace += ch;  // hold leading spaces until we know whether they are data
                } else if (ch == ',') {
                    // An empty (or all-space) field, then the next field starts.
                    field = heldSpace;
                    if (!finishField()) return fail(recordLine, tooManyFields);
                } else if (isLineBreak) {
                    // An empty last field, then the record ends and the next line begins.
                    field = heldSpace;
                    if (!finishField()) return fail(recordLine, tooManyFields);
                    finishRecord();
                    ++line;
                    recordLine = line;
                } else {
                    // Any other byte starts an unquoted field; the held spaces become part of it.
                    field = heldSpace;
                    heldSpace.clear();
                    field += ch;
                    state = State::Unquoted;
                }
                break;

            // Inside an unquoted field: a comma or line break ends it, and a quote is an error.
            case State::Unquoted:
                if (ch == ',') {
                    if (!finishField()) return fail(recordLine, tooManyFields);
                    state = State::FieldStart;
                } else if (isLineBreak) {
                    if (!finishField()) return fail(recordLine, tooManyFields);
                    finishRecord();
                    ++line;
                    recordLine = line;
                    state = State::FieldStart;
                } else if (ch == '"') {
                    return fail(line, "has a double quote inside a field that is not quoted");
                } else {
                    field += ch;
                }
                break;

            // Inside a quoted field: everything is data until a quote that is not doubled.
            case State::Quoted:
                if (ch == '"') {
                    if (pos + 1 < text.size() && text[pos + 1] == '"') {
                        field += '"';  // a doubled quote is one literal quote
                        ++pos;         // skip the second quote; the loop skips the first
                    } else {
                        state = State::AfterQuote;  // a single quote closes the field
                    }
                } else {
                    field.append(text.substr(pos, width));  // commas and line breaks are data here
                    if (isLineBreak) {
                        ++line;  // keep line numbers right for any later error message
                    }
                }
                break;

            // After a closing quote: only a comma, a line break or trailing spaces may follow.
            case State::AfterQuote:
                if (ch == ',') {
                    if (!finishField()) return fail(recordLine, tooManyFields);
                    state = State::FieldStart;
                } else if (isLineBreak) {
                    if (!finishField()) return fail(recordLine, tooManyFields);
                    finishRecord();
                    ++line;
                    recordLine = line;
                    state = State::FieldStart;
                } else if (!isBlank(ch)) {
                    return fail(line, "has text after a closing quote");
                }
                break;
        }
        // Step past this byte, or past both bytes of a CRLF.
        pos += width;
    }

    // End of text: close whatever the last line left open.
    if (state == State::Quoted) {
        return fail(quoteLine, "opens a quote that is never closed");
    }
    // A file that does not end with a line break still has its last record to finish.
    const bool nothingPending = state == State::FieldStart && fields.empty() && heldSpace.empty();
    if (!nothingPending) {
        if (state == State::FieldStart) {
            field = heldSpace;
        }
        if (!finishField()) return fail(recordLine, tooManyFields);
        finishRecord();
    }
    return result;
}

}  // namespace planner
