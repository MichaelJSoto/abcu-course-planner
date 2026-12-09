// ============================================================================
// test_catalog.cpp
// Programmer: Michael Soto
// Date: November 22, 2026
// Version: 2.4.4
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
//
// Intent:
//   Test catalog loading end to end: the real ABCU file, the bad input files from the code
//   review (tests/fixtures/code_review), every validation rule, the size limits, and the
//   order of messages.
//
// Decision:
//   The ABCU file is read from data/ exactly as SNHU supplied it (Windows line endings), so
//   the test proves the loader on the real bytes, not a cleaned-up copy.
// ============================================================================
#include <string>

#include "doctest.h"
#include "planner/catalog.hpp"

using planner::Course;
using planner::loadCatalogFile;
using planner::LoadResult;
using planner::parseCatalog;

namespace {

// Where the real ABCU catalog and the code review's bad-input files live.
const std::string kDataDir = std::string(PLANNER_SOURCE_DIR) + "/data/";
const std::string kFixtures = std::string(PLANNER_SOURCE_DIR) + "/tests/fixtures/";

}  // namespace

// Regression check on the real CS 300 catalog: same courses, titles and prerequisites.
TEST_CASE("the ABCU catalog loads all eight courses with their prerequisites") {
    const LoadResult result = loadCatalogFile(kDataDir + "abcu_catalog.csv");
    REQUIRE(result.ok());
    CHECK(result.errors.empty());
    CHECK(result.warnings.empty());
    const auto& catalog = *result.catalog;
    CHECK(catalog.size() == 8);
    const Course* course = catalog.find("CSCI400");
    REQUIRE(course != nullptr);
    CHECK(course->title == "Large Software Development");
    CHECK(course->prerequisites == std::vector<std::string>{"CSCI301", "CSCI350"});
    CHECK(course->line == 7);
    const Course* math = catalog.find("MATH201");
    REQUIRE(math != nullptr);
    CHECK(math->prerequisites.empty());  // "MATH201,Discrete Mathematics,," has no blanks
}

// Replays the code review file whose quoted title CS 300 split into fake prerequisites.
TEST_CASE("the quoted title from the code review loads as one title (finding A9)") {
    const LoadResult result = loadCatalogFile(kFixtures + "code_review/2_quoted_title.csv");
    REQUIRE(result.ok());
    const Course* course = result.catalog->find("CSCI330");
    REQUIRE(course != nullptr);
    CHECK(course->title == "Software Design, Testing, and Security");
    CHECK(course->prerequisites == std::vector<std::string>{"CSCI200"});
}

// Advisors type in any case and spreadsheets add spaces, so both are normalized.
TEST_CASE("numbers and prerequisites are trimmed and uppercased") {
    const LoadResult result = parseCatalog(" csci100 , Intro \nCsci200,Data, csci100 \n", "t");
    REQUIRE(result.ok());
    const Course* course = result.catalog->find("CSCI200");
    REQUIRE(course != nullptr);
    CHECK(course->prerequisites == std::vector<std::string>{"CSCI100"});
    CHECK(result.catalog->find("CSCI100")->title == "Intro");
}

// Order in the file does not matter: prerequisites are checked after the whole file is read.
TEST_CASE("a prerequisite defined on a later line is accepted") {
    const LoadResult result = parseCatalog("CSCI200,Data,CSCI100\nCSCI100,Intro\n", "t");
    CHECK(result.ok());
}

// A typo in a prerequisite must be caught, or the course could never be scheduled.
TEST_CASE("a prerequisite that is not in the file is an error with its line") {
    const LoadResult result = parseCatalog("CSCI100,Intro\nCSCI200,Data,CSCI150\n", "t");
    CHECK_FALSE(result.ok());
    REQUIRE(result.errors.size() == 1);
    CHECK(result.errors[0].line == 2);
    CHECK(result.errors[0].message ==
          "lists prerequisite CSCI150 for CSCI200, which is not a course in the file");
}

// The loader stops at a CSV error instead of building courses from a half-parsed file.
TEST_CASE("broken quoting stops the load with the CSV error") {
    const LoadResult result = parseCatalog("CSCI100,\"Intro\n", "t");
    CHECK_FALSE(result.ok());
    REQUIRE(result.errors.size() == 1);
    CHECK(result.errors[0].line == 1);
}

// Line 0 marks a whole-file problem rather than a problem on one line.
TEST_CASE("a missing file is an error, not a crash") {
    const LoadResult result = loadCatalogFile(kDataDir + "does_not_exist.csv");
    CHECK_FALSE(result.ok());
    REQUIRE(result.errors.size() == 1);
    CHECK(result.errors[0].line == 0);
}

// ---- Validation added in 2.1.0 ----------------------------------------------

namespace {

// The first error message, or "" when there is none.
std::string firstError(const LoadResult& result) {
    return result.errors.empty() ? std::string() : result.errors.front().message;
}

}  // namespace

// CS 300 silently dropped the second line; now the advisor sees both line numbers.
TEST_CASE("a repeated course number refuses the file and names both lines (finding A7)") {
    const LoadResult result = loadCatalogFile(kFixtures + "code_review/3_duplicate.csv");
    CHECK_FALSE(result.ok());
    REQUIRE(result.errors.size() == 1);
    CHECK(result.errors[0].line == 3);
    CHECK(result.errors[0].message == "repeats course number CSCI100, first defined on line 1");
}

// CS 300 turned a line starting with a comma into a course with an empty number.
TEST_CASE("a line with no course number refuses the file (finding A10)") {
    const LoadResult result = loadCatalogFile(kFixtures + "code_review/4_leading_comma.csv");
    CHECK_FALSE(result.ok());
    REQUIRE(result.errors.size() == 1);
    CHECK(result.errors[0].line == 2);
    CHECK(result.errors[0].message == "has no course number");
}

// One file with six different mistakes: each one gets its own message and line.
TEST_CASE("malformed numbers, titles and prerequisites are each reported with their line") {
    const std::string text =
        "CSCI100,Intro\n"                            // line 1: fine
        "CSCI10,Short number\n"                      // line 2: bad number
        "CSCI200\n"                                  // line 3: no title
        "CSCI201,  \n"                               // line 4: blank title
        "CSCI202,Ok title,CSCI1000\n"                // line 5: bad prerequisite
        "CSCI203,Self,CSCI203\n"                     // line 6: its own prerequisite
        "CSCI204,Data \x1B[2JStructures,CSCI100\n";  // line 7: escape sequence in the title
    const LoadResult result = parseCatalog(text, "t");
    // The file is refused, and the six errors come back in line order, one per bad line.
    CHECK_FALSE(result.ok());
    REQUIRE(result.errors.size() == 6);
    CHECK(result.errors[0].line == 2);
    CHECK(result.errors[0].message ==
          "has course number \"CSCI10\", which is not 2 to 4 letters followed by 3 digits");
    CHECK(result.errors[1].line == 3);
    CHECK(result.errors[1].message == "has a course number but no title");
    CHECK(result.errors[2].line == 4);
    CHECK(result.errors[2].message == "has no title");
    CHECK(result.errors[3].line == 5);
    CHECK(result.errors[3].message ==
          "lists prerequisite \"CSCI1000\", which is not a course number");
    CHECK(result.errors[4].line == 6);
    CHECK(result.errors[4].message == "lists CSCI203 as its own prerequisite");
    // The escape sequence is named as a control character, never printed back.
    CHECK(result.errors[5].line == 7);
    CHECK(result.errors[5].message == "has a title that contains a control character");
}

// CWE-150: an escape sequence in the file must not reach the terminal through an error.
TEST_CASE("an unsafe value is never echoed into a message") {
    const LoadResult result = parseCatalog("CS\x1B[31m1,Title\n", "t");
    REQUIRE(result.errors.size() == 1);
    CHECK(result.errors[0].message.find('\x1B') == std::string::npos);
    CHECK(result.errors[0].message ==
          "has course number a value that cannot be shown, which is not 2 to 4 letters "
          "followed by 3 digits");
}

// One mistake gets one message, not a second copy from every course that needs it.
TEST_CASE("a course that fails validation is not also reported as missing") {
    // CSCI100 has no title, so it is refused; CSCI200 should not add a second error for it.
    const LoadResult result = parseCatalog("CSCI100,\nCSCI200,Data Structures,CSCI100\n", "t");
    REQUIRE(result.errors.size() == 1);
    CHECK(result.errors[0].line == 1);
}

// A harmless repeat is fixed and reported as a warning instead of refusing the file.
TEST_CASE("a repeated prerequisite on one line is a warning and is kept once") {
    const LoadResult result = parseCatalog("AB100,One\nAB200,Two,AB100,ab100\n", "t");
    REQUIRE(result.ok());
    REQUIRE(result.warnings.size() == 1);
    CHECK(result.warnings[0].line == 2);
    CHECK(result.catalog->find("AB200")->prerequisites == std::vector<std::string>{"AB100"});
}

// Each size limit protects memory and time against a huge or hostile file.
TEST_CASE("the limits refuse oversized titles, prerequisite lists, catalogs and files") {
    planner::LoadLimits limits;
    limits.maxTitleBytes = 10;
    CHECK(firstError(parseCatalog("AB100,This title is too long\n", "t", limits)) ==
          "has a title longer than 10 characters");

    limits = planner::LoadLimits{};
    limits.maxPrerequisites = 2;
    const std::string many = "AB100,a\nAB101,b\nAB102,c\nAB200,d,AB100,AB101,AB102\n";
    CHECK(firstError(parseCatalog(many, "t", limits)) == "lists more than 2 prerequisites");

    limits = planner::LoadLimits{};
    limits.maxCourses = 2;
    const LoadResult tooMany = parseCatalog("AB100,a\nAB101,b\nAB102,c\n", "t", limits);
    REQUIRE(tooMany.errors.size() == 1);
    CHECK(tooMany.errors[0].line == 3);
    CHECK(tooMany.errors[0].message == "goes past the limit of 2 courses in one catalog");

    limits = planner::LoadLimits{};
    limits.maxFileBytes = 100;  // the ABCU file is 349 bytes
    const LoadResult tooBig = loadCatalogFile(kDataDir + "abcu_catalog.csv", limits);
    CHECK_FALSE(tooBig.ok());
    CHECK(firstError(tooBig) == "the file is 349 bytes, over the limit of 100 bytes");
}

// Nothing to load is an error, so the menu never reports "0 courses loaded" as success.
TEST_CASE("an empty file or a folder is refused") {
    CHECK(firstError(parseCatalog("", "t")) == "the file has no courses");
    CHECK(firstError(parseCatalog("\n\n  \n", "t")) == "the file has no courses");
    const LoadResult folder = loadCatalogFile(kDataDir);
    CHECK_FALSE(folder.ok());
    CHECK(firstError(folder).rfind("could not open the file", 0) == 0);
}

// The advisor can fix the whole file in one pass instead of one error per reload.
TEST_CASE("every error in a file is reported in line order, not just the first") {
    const LoadResult result =
        parseCatalog("AB200,Two,ZZ999\n,No number\nAB100,One\nAB100,Again\n", "t");
    REQUIRE(result.errors.size() == 3);
    CHECK(result.errors[0].line == 1);  // missing prerequisite, found in the second pass
    CHECK(result.errors[1].line == 2);
    CHECK(result.errors[2].line == 4);
}
