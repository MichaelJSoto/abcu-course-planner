// ============================================================================
// test_csv.cpp
// Programmer: Michael Soto
// Date: November 18, 2026
// Version: 2.0.0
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

using Fields = std::vector<std::string>;

}  // namespace

TEST_CASE("plain records split on commas, with line numbers") {
    const CsvResult result = parseCsv("CSCI100,Intro\nCSCI200,Data Structures,CSCI100\n");
    REQUIRE_FALSE(result.error);
    REQUIRE(result.records.size() == 2);
    CHECK(result.records[0].fields == Fields{"CSCI100", "Intro"});
    CHECK(result.records[0].line == 1);
    CHECK(result.records[1].fields == Fields{"CSCI200", "Data Structures", "CSCI100"});
    CHECK(result.records[1].line == 2);
}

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

TEST_CASE("a quoted title keeps its commas (code review finding A9)") {
    const CsvResult result =
        parseCsv("CSCI330,\"Software Design, Testing, and Security\",CSCI200\n");
    REQUIRE_FALSE(result.error);
    REQUIRE(result.records.size() == 1);
    CHECK(result.records[0].fields ==
          Fields{"CSCI330", "Software Design, Testing, and Security", "CSCI200"});
}

TEST_CASE("doubled quotes inside a quoted field become one quote") {
    const CsvResult result = parseCsv("X100,\"The \"\"Big\"\" Picture\"\n");
    REQUIRE_FALSE(result.error);
    CHECK(result.records[0].fields == Fields{"X100", "The \"Big\" Picture"});
}

TEST_CASE("a line break inside quotes is data, and line numbers keep counting") {
    const CsvResult result = parseCsv("A100,\"two\nlines\"\nB200,next\n");
    REQUIRE_FALSE(result.error);
    REQUIRE(result.records.size() == 2);
    CHECK(result.records[0].fields == Fields{"A100", "two\nlines"});
    CHECK(result.records[1].line == 3);
}

TEST_CASE("empty fields and trailing commas are kept as empty strings") {
    const CsvResult result = parseCsv("MATH201,Discrete Mathematics,,\n,,\n");
    REQUIRE_FALSE(result.error);
    REQUIRE(result.records.size() == 2);
    CHECK(result.records[0].fields == Fields{"MATH201", "Discrete Mathematics", "", ""});
    CHECK(result.records[1].fields == Fields{"", "", ""});
}

TEST_CASE("empty lines produce no record") {
    const CsvResult result = parseCsv("\nA,B\n\n\r\nC,D\n\n");
    REQUIRE_FALSE(result.error);
    REQUIRE(result.records.size() == 2);
    CHECK(result.records[0].line == 2);
    CHECK(result.records[1].line == 5);
}

TEST_CASE("a UTF-8 byte order mark at the start is not data") {
    const CsvResult result = parseCsv(
        "\xEF\xBB\xBF"
        "CSCI100,Intro\n");
    REQUIRE_FALSE(result.error);
    CHECK(result.records[0].fields[0] == "CSCI100");
}

TEST_CASE("spaces around a quoted field are tolerated; spaces in plain fields are kept") {
    const CsvResult result = parseCsv("A100, \"Quoted, Title\" ,  plain  \n");
    REQUIRE_FALSE(result.error);
    CHECK(result.records[0].fields == Fields{"A100", "Quoted, Title", "  plain  "});
}

TEST_CASE("the last line does not need a line break") {
    const CsvResult result = parseCsv("A,B\nC,");
    REQUIRE_FALSE(result.error);
    REQUIRE(result.records.size() == 2);
    CHECK(result.records[1].fields == Fields{"C", ""});
}

TEST_CASE("an unclosed quote is refused at the line where it opened") {
    const CsvResult result = parseCsv("A,B\nC,\"never closed\nD,E\n");
    REQUIRE(result.error);
    CHECK(result.error->line == 2);
    CHECK(result.error->message == "opens a quote that is never closed");
}

TEST_CASE("a quote inside an unquoted field is refused") {
    const CsvResult result = parseCsv("A,B\nCSCI330,Software \"Design\"\n");
    REQUIRE(result.error);
    CHECK(result.error->line == 2);
    CHECK(result.error->message == "has a double quote inside a field that is not quoted");
    CHECK(result.records.size() == 1);  // records before the bad line were read
}

TEST_CASE("text after a closing quote is refused") {
    const CsvResult result = parseCsv("X100,\"Title\"extra\n");
    REQUIRE(result.error);
    CHECK(result.error->line == 1);
    CHECK(result.error->message == "has text after a closing quote");
}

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

TEST_CASE("a record with too many fields is refused") {
    CsvLimits limits;
    limits.maxFields = 3;
    CHECK_FALSE(parseCsv("A,B,C\n", limits).error);
    const CsvResult result = parseCsv("A,B,C\nD,E,F,G\n", limits);
    REQUIRE(result.error);
    CHECK(result.error->line == 2);
    CHECK(result.error->message == "has more than 3 values");
}
