// ============================================================================
// test_menu.cpp
// Programmer: Michael Soto
// Date: November 18, 2026
// Version: 2.0.0
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
//
// Intent:
//   Drive whole menu sessions with scripted input, the way an advisor would type them, and
//   check what the program prints.
//
// Decision:
//   The scripts replay the CS 300 sample session (load, list, look up csci400, a bad option,
//   exit), so the enhanced program is held to the behavior the original was graded on.
// ============================================================================
#include <sstream>
#include <string>

#include "doctest.h"
#include "planner/menu.hpp"

namespace {

const std::string kCatalog = std::string(PLANNER_SOURCE_DIR) + "/data/abcu_catalog.csv";

// Runs one menu session on the given keystrokes and returns everything it printed.
std::string runSession(const std::string& keystrokes, const std::string& catalog = kCatalog) {
    std::istringstream in(keystrokes);
    std::ostringstream out;
    planner::Menu menu(in, out, catalog);
    menu.run();
    return out.str();
}

bool contains(const std::string& text, const std::string& part) {
    return text.find(part) != std::string::npos;
}

}  // namespace

TEST_CASE("the CS 300 sample session still works") {
    const std::string output = runSession("1\n\n2\n3\ncsci400\n8\n9\n");
    CHECK(contains(output, "Welcome to the course planner."));
    CHECK(contains(output, "Courses loaded successfully. 8 courses read."));
    CHECK(contains(output,
                   "CSCI100, Introduction to Computer Science\n"
                   "CSCI101, Introduction to Programming in C++\n"));
    CHECK(contains(output,
                   "CSCI400, Large Software Development\n"
                   "Prerequisites:\n"
                   "  CSCI301, Advanced Programming in C++\n"
                   "  CSCI350, Operating Systems\n"));
    CHECK(contains(output, "8 is not a valid option."));
    CHECK(contains(output, "Thank you for using the course planner!"));
}

TEST_CASE("options 2 and 3 ask for a catalog first") {
    const std::string output = runSession("2\n3\n9\n");
    CHECK(contains(output, "Please load the data first by choosing option 1."));
    CHECK_FALSE(contains(output, "What course do you want to know about?"));
}

TEST_CASE("an unknown course is reported by number") {
    const std::string output = runSession("1\n\n3\ncsci999\n9\n");
    CHECK(contains(output, "Course CSCI999 was not found."));
}

TEST_CASE("a course without prerequisites says none") {
    const std::string output = runSession("1\n\n3\nCSCI100\n9\n");
    CHECK(contains(output, "CSCI100, Introduction to Computer Science\nPrerequisites: none\n"));
}

TEST_CASE("the session ends cleanly when input runs out") {
    const std::string output = runSession("1\n\n");
    CHECK(contains(output, "Courses loaded successfully."));
    CHECK_FALSE(contains(output, "Thank you"));
}

TEST_CASE("a file that cannot be opened is reported and nothing is loaded") {
    const std::string output = runSession("1\nmissing.csv\n2\n9\n");
    CHECK(contains(output, "Error: could not open the file missing.csv."));
    CHECK(contains(output, "The data could not be loaded."));
    CHECK(contains(output, "Please load the data first by choosing option 1."));
}
