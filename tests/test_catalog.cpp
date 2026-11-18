// ============================================================================
// test_catalog.cpp
// Programmer: Michael Soto
// Date: November 18, 2026
// Version: 2.0.0
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
//
// Intent:
//   Test catalog loading end to end: the real ABCU file, the quoted-title file from the
//   Milestone One code review, and the errors and warnings a load can return.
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

const std::string kDataDir = std::string(PLANNER_SOURCE_DIR) + "/data/";
const std::string kFixtures = std::string(PLANNER_SOURCE_DIR) + "/tests/fixtures/";

}  // namespace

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

TEST_CASE("the quoted title from the code review loads as one title (finding A9)") {
    const LoadResult result = loadCatalogFile(kFixtures + "quoted_title.csv");
    REQUIRE(result.ok());
    const Course* course = result.catalog->find("CSCI330");
    REQUIRE(course != nullptr);
    CHECK(course->title == "Software Design, Testing, and Security");
    CHECK(course->prerequisites == std::vector<std::string>{"CSCI200"});
}

TEST_CASE("numbers and prerequisites are trimmed and uppercased") {
    const LoadResult result = parseCatalog(" csci100 , Intro \nCsci200,Data, csci100 \n", "t");
    REQUIRE(result.ok());
    const Course* course = result.catalog->find("CSCI200");
    REQUIRE(course != nullptr);
    CHECK(course->prerequisites == std::vector<std::string>{"CSCI100"});
    CHECK(result.catalog->find("CSCI100")->title == "Intro");
}

TEST_CASE("a prerequisite defined on a later line is accepted") {
    const LoadResult result = parseCatalog("CSCI200,Data,CSCI100\nCSCI100,Intro\n", "t");
    CHECK(result.ok());
}

TEST_CASE("a prerequisite that is not in the file is an error with its line") {
    const LoadResult result = parseCatalog("CSCI100,Intro\nCSCI200,Data,CSCI150\n", "t");
    CHECK_FALSE(result.ok());
    REQUIRE(result.errors.size() == 1);
    CHECK(result.errors[0].line == 2);
    CHECK(result.errors[0].message ==
          "lists prerequisite CSCI150 for CSCI200, which is not a course in the file");
}

TEST_CASE("broken quoting stops the load with the CSV error") {
    const LoadResult result = parseCatalog("CSCI100,\"Intro\n", "t");
    CHECK_FALSE(result.ok());
    REQUIRE(result.errors.size() == 1);
    CHECK(result.errors[0].line == 1);
}

TEST_CASE("a missing file is an error, not a crash") {
    const LoadResult result = loadCatalogFile(kDataDir + "does_not_exist.csv");
    CHECK_FALSE(result.ok());
    REQUIRE(result.errors.size() == 1);
    CHECK(result.errors[0].line == 0);
}
