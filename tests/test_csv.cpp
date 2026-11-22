// ============================================================================
// test_csv.cpp
// Programmer: Michael Soto
// Date: November 22, 2026
// Version: 2.4.2
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
//
// Intent:
//   Test the RFC 4180 parser: the cases a real catalog contains, the quoting rules that
//   CS 300 got wrong (code review finding A9), and every way a record is refused.
//
// Decision:
//   Each refusal test checks the reported line number as well as the fact of the refusal,
//   because an advisor fixing a file needs to know where to look.
// ============================================================================
#include <string>

#include "doctest.h"
#include "planner/csv.hpp"

using planner::CsvLimits;
using planner::CsvResult;
using planner::parseCsv;

namespace {

// The fields of one record, written as a list so the expected values read like the CSV.
using Fields = std::vector<std::string>;

}  // namespace

// Baseline for the edge cases below. Line numbers start at 1, as in a text editor.
TEST_CASE("plain records split on commas, with line numbers") {
    const CsvResult result = parseCsv("CSCI100,Intro\nCSCI200,Data Structures,CSCI100\n");
    REQUIRE_FALSE(result.error);
    REQUIRE(result.records.size() == 2);
    CHECK(result.records[0].fields == Fields{"CSCI100", "Intro"});
    CHECK(result.records[0].line == 1);
    CHECK(result.records[1].fields == Fields{"CSCI200", "Data Structures", "CSCI100"});
    CHECK(result.records[1].line == 2);
}

// The ABCU file has Windows line endings; files saved on other systems must load the same.
TEST_CASE("CRLF, LF and CR line endings give the same records") {
    const Fields first{"A", "B"};
    const Fields second{"C", "D"};
    for (const char* text : {"A,B\r\nC,D\r\n", "A,B\nC,D\n", "A,B\rC,D\r", "A,B\r\nC,D"}) {
        const CsvResult result = parseCsv(text);
        REQUIRE_FALSE(result.error);
        REQUIRE(result.records.size() == 2);
        CHECK(result.records[0].fields == first);
        CHECK(result.records[1].fields == second);
        CHECK(result.records[1].line == 2);
    }
}

// The exact title CS 300 broke apart: a comma inside quotes is part of the title.
TEST_CASE("a quoted title keeps its commas (code review finding A9)") {
    const CsvResult result =
        parseCsv("CSCI330,\"Software Design, Testing, and Security\",CSCI200\n");
    REQUIRE_FALSE(result.error);
    REQUIRE(result.records.size() == 1);
    CHECK(result.records[0].fields ==
          Fields{"CSCI330", "Software Design, Testing, and Security", "CSCI200"});
}

// RFC 4180 writes a quote inside a quoted field as two quotes.
TEST_CASE("doubled quotes inside a quoted field become one quote") {
    const CsvResult result = parseCsv("X100,\"The \"\"Big\"\" Picture\"\n");
    REQUIRE_FALSE(result.error);
    CHECK(result.records[0].fields == Fields{"X100", "The \"Big\" Picture"});
}

// Error messages after a multi-line field must still point at the right line.
TEST_CASE("a line break inside quotes is data, and line numbers keep counting") {
    const CsvResult result = parseCsv("A100,\"two\nlines\"\nB200,next\n");
    REQUIRE_FALSE(result.error);
    REQUIRE(result.records.size() == 2);
    CHECK(result.records[0].fields == Fields{"A100", "two\nlines"});
    CHECK(result.records[1].line == 3);
}

// The parser keeps empties; the loader decides that they are not prerequisites.
TEST_CASE("empty fields and trailing commas are kept as empty strings") {
    const CsvResult result = parseCsv("MATH201,Discrete Mathematics,,\n,,\n");
    REQUIRE_FALSE(result.error);
    REQUIRE(result.records.size() == 2);
    CHECK(result.records[0].fields == Fields{"MATH201", "Discrete Mathematics", "", ""});
    CHECK(result.records[1].fields == Fields{"", "", ""});
}

// A blank line, even a lone CRLF, is skipped, but it still counts toward line numbers.
TEST_CASE("empty lines produce no record") {
    const CsvResult result = parseCsv("\nA,B\n\n\r\nC,D\n\n");
    REQUIRE_FALSE(result.error);
    REQUIRE(result.records.size() == 2);
    CHECK(result.records[0].line == 2);
    CHECK(result.records[1].line == 5);
}

// Without this, Excel's marker would become part of the first course number.
TEST_CASE("a UTF-8 byte order mark at the start is not data") {
    const CsvResult result = parseCsv(
        "\xEF\xBB\xBF"
        "CSCI100,Intro\n");
    REQUIRE_FALSE(result.error);
    CHECK(result.records[0].fields[0] == "CSCI100");
}

// Plain fields keep their spaces so the loader can trim them in one place.
TEST_CASE("spaces around a quoted field are tolerated; spaces in plain fields are kept") {
    const CsvResult result = parseCsv("A100, \"Quoted, Title\" ,  plain  \n");
    REQUIRE_FALSE(result.error);
    CHECK(result.records[0].fields == Fields{"A100", "Quoted, Title", "  plain  "});
}

// Many editors save the last line without one, and that line must not be lost.
TEST_CASE("the last line does not need a line break") {
    const CsvResult result = parseCsv("A,B\nC,");
    REQUIRE_FALSE(result.error);
    REQUIRE(result.records.size() == 2);
    CHECK(result.records[1].fields == Fields{"C", ""});
}

// Pointing at the opening quote, not the end of the file, tells the advisor where to look.
TEST_CASE("an unclosed quote is refused at the line where it opened") {
    const CsvResult result = parseCsv("A,B\nC,\"never closed\nD,E\n");
    REQUIRE(result.error);
    CHECK(result.error->line == 2);
    CHECK(result.error->message == "opens a quote that is never closed");
}

// Strict parsing: a stray quote is a mistake to report, not something to guess about.
TEST_CASE("a quote inside an unquoted field is refused") {
    const CsvResult result = parseCsv("A,B\nCSCI330,Software \"Design\"\n");
    REQUIRE(result.error);
    CHECK(result.error->line == 2);
    CHECK(result.error->message == "has a double quote inside a field that is not quoted");
    CHECK(result.records.size() == 1);  // records before the bad line were read
}

// Strict parsing: only spaces, a comma or a line break may follow a closing quote.
TEST_CASE("text after a closing quote is refused") {
    const CsvResult result = parseCsv("X100,\"Title\"extra\n");
    REQUIRE(result.error);
    CHECK(result.error->line == 1);
    CHECK(result.error->message == "has text after a closing quote");
}

// Limits a hostile file with one endless line, a memory exhaustion risk.
TEST_CASE("a record longer than the byte limit is refused") {
    CsvLimits limits;
    limits.maxRecordBytes = 16;
    const CsvResult ok = parseCsv("A100,Short\n", limits);
    CHECK_FALSE(ok.error);
    const CsvResult result = parseCsv("A100,Short\nB200,This title is far too long\n", limits);
    REQUIRE(result.error);
    CHECK(result.error->line == 2);
    CHECK(result.error->message == "is longer than 16 bytes");
}

// Limits a line with thousands of commas, which would build thousands of fields.
TEST_CASE("a record with too many fields is refused") {
    CsvLimits limits;
    limits.maxFields = 3;
    CHECK_FALSE(parseCsv("A,B,C\n", limits).error);
    const CsvResult result = parseCsv("A,B,C\nD,E,F,G\n", limits);
    REQUIRE(result.error);
    CHECK(result.error->line == 2);
    CHECK(result.error->message == "has more than 3 values");
}
