// ============================================================================
// test_menu.cpp
// Programmer: Michael Soto
// Date: November 18, 2026
// Version: 2.3.0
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
    CHECK(contains(output, "Error: could not open the file \"missing.csv\"."));
    CHECK(contains(output, "The data could not be loaded."));
    CHECK(contains(output, "Please load the data first by choosing option 1."));
}

// ---- Added in 2.1.0 ------------------------------------------------------------

TEST_CASE("a failed reload keeps the catalog in use (code review finding A8)") {
    // The code review's demo: load the real catalog, then a bad file, then list the courses.
    const std::string bad =
        std::string(PLANNER_SOURCE_DIR) + "/tests/fixtures/code_review/3_duplicate.csv";
    const std::string output = runSession("1\n\n1\n" + bad + "\n2\n9\n");
    CHECK(
        contains(output, "Error: line 3 repeats course number CSCI100, first defined on line 1."));
    CHECK(contains(output, "The catalog already loaded is still in use (8 courses)."));
    CHECK(contains(output, "MATH201, Discrete Mathematics"));  // option 2 still lists all 8
    CHECK_FALSE(contains(output, "Please load the data first"));
}

TEST_CASE("typed text that is not a course number is refused without being echoed") {
    const std::string output = runSession("1\n\n3\n\x1B[2Jcsci400\n9\n");
    CHECK(contains(output, "That is not a course number."));
    CHECK_FALSE(contains(output, "\x1B"));
}

TEST_CASE("an unsafe or long menu choice is not echoed") {
    const std::string output = runSession("\x1B[31m7\nthis is a very long answer\n9\n");
    CHECK_FALSE(contains(output, "\x1B"));
    CHECK(contains(output, "That is not a valid option."));
    CHECK_FALSE(contains(output, "this is a very long answer is not"));
}

// ---- Added in 2.2.0 ------------------------------------------------------------

TEST_CASE("option 4 lists every prerequisite of CSCI400 and its longest chain") {
    const std::string output = runSession("1\n\n4\ncsci400\n9\n");
    CHECK(contains(output, "   4. Print All Prerequisites.\n"));
    CHECK(contains(output,
                   "CSCI400, Large Software Development\n"
                   "Every course a student must finish first, in an order they can be taken "
                   "(7 courses):\n"
                   "  CSCI100, Introduction to Computer Science\n"
                   "  MATH201, Discrete Mathematics\n"
                   "  CSCI101, Introduction to Programming in C++\n"
                   "  CSCI200, Data Structures\n"
                   "  CSCI301, Advanced Programming in C++\n"
                   "  CSCI300, Introduction to Algorithms\n"
                   "  CSCI350, Operating Systems\n"
                   "Longest chain (6 courses, so at least 6 terms): "
                   "CSCI100 -> CSCI101 -> CSCI200 -> CSCI300 -> CSCI350 -> CSCI400\n"));
}

TEST_CASE("option 4 on a course with no prerequisites says so") {
    const std::string output = runSession("1\n\n4\nMATH201\n9\n");
    CHECK(contains(output,
                   "MATH201, Discrete Mathematics\n"
                   "No prerequisites: a student can take it in any term.\n"));
}

TEST_CASE("the code review's loop file is refused at the menu") {
    const std::string loop =
        std::string(PLANNER_SOURCE_DIR) + "/tests/fixtures/code_review/1_cycle.csv";
    const std::string output = runSession("1\n" + loop + "\n9\n");
    CHECK(contains(output,
                   "Error: line 2 starts a prerequisite loop: CSCI200 requires CSCI300, "
                   "which requires CSCI200, so no student could finish these courses."));
    CHECK(contains(output, "The data could not be loaded."));
}

// ---- Added in 2.3.0 ------------------------------------------------------------

TEST_CASE("option 5 plans the ABCU catalog in 6 terms and says it is the shortest") {
    const std::string output = runSession("1\n\n5\n\n\n9\n");
    CHECK(contains(output, "   5. Build Semester Plan.\n"));
    CHECK(contains(output,
                   "Semester plan, at most 3 courses per term:\n"
                   "Term 1\n"
                   "  CSCI100, Introduction to Computer Science\n"
                   "  MATH201, Discrete Mathematics\n"
                   "Term 2\n"
                   "  CSCI101, Introduction to Programming in C++\n"
                   "Term 3\n"
                   "  CSCI200, Data Structures\n"
                   "  CSCI301, Advanced Programming in C++\n"
                   "Term 4\n"
                   "  CSCI300, Introduction to Algorithms\n"
                   "Term 5\n"
                   "  CSCI350, Operating Systems\n"
                   "Term 6\n"
                   "  CSCI400, Large Software Development\n"
                   "8 courses in 6 terms. No plan can use fewer than 6 terms, so this plan is the "
                   "shortest possible.\n"));
}

TEST_CASE("option 5 counts completed courses and their prerequisites as done") {
    const std::string output = runSession("1\n\n5\n2\ncsci200, math201\n9\n");
    CHECK(contains(output,
                   "Counted as completed, with their prerequisites (4): CSCI100, CSCI101, "
                   "CSCI200, MATH201\n"));
    CHECK(contains(output, "Semester plan, at most 2 courses per term:\n"));
    CHECK(contains(output, "4 courses in 3 terms."));
}

TEST_CASE("option 5 refuses a bad limit or an unknown completed course") {
    CHECK(contains(runSession("1\n\n5\n0\n9\n"), "That is not a number from 1 to 6."));
    CHECK(contains(runSession("1\n\n5\n12\n9\n"), "That is not a number from 1 to 6."));
    CHECK(contains(runSession("1\n\n5\n3\nCSCI999\n9\n"), "Course CSCI999 was not found."));
    const std::string unsafe = runSession("1\n\n5\n3\n\x1B[2J\n9\n");
    CHECK(contains(unsafe, "One of the completed courses is not a course number."));
    CHECK_FALSE(contains(unsafe, "\x1B"));
}

TEST_CASE("option 2 no longer calls the alphabetical list a schedule (finding A2)") {
    const std::string output = runSession("1\n\n2\n9\n");
    CHECK(contains(output, "Here is the course list, in alphanumeric order:"));
    CHECK_FALSE(contains(output, "sample schedule"));
}
