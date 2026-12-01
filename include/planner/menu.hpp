// ============================================================================
// menu.hpp
// Programmer: Michael Soto
// Date: December 1, 2026
// Version: 2.4.3
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
// Origin: displayMenu, printCourseList, printCourse and main in ProjectTwo.cpp (CS 300).
//
// Intent:
//   Run the advisor's menu: load a catalog, print the course list, print one course with
//   its prerequisites, print every course a student must finish before a given one, and
//   build a term-by-term semester plan.
//
// Decision:
//   The menu reads from any std::istream and writes to any std::ostream instead of using
//   std::cin and std::cout directly, so the tests can drive a whole session with scripted
//   input and check every line of output. Menu choices are named constants rather than the
//   bare string literals CS 300 compared against (code review finding A4).
// ============================================================================
#pragma once

#include <iosfwd>
#include <optional>
#include <string>

#include "planner/catalog.hpp"

namespace planner {

/// The menu options. The numbers match the CS 300 menu, so advisors see what they know.
enum class MenuChoice {
    LoadCatalog = 1,
    PrintCourseList = 2,
    PrintCourse = 3,
    PrintAllPrerequisites = 4,
    BuildSemesterPlan = 5,
    Exit = 9,
};

/// The advisor's menu session. It holds the catalog in use and replaces it only after a new
/// file loads with no errors, so a bad reload never costs the advisor the good catalog
/// (finding A8).
class Menu {
public:
    /// in and out must outlive the menu; defaultCatalog is offered when the advisor presses
    /// Enter at the file-name prompt.
    Menu(std::istream& in, std::ostream& out, std::string defaultCatalog);

    /// Shows the menu until the advisor chooses Exit or the input ends.
    void run();

private:
    bool readLine(std::string& line);
    void displayMenu() const;
    void loadCatalog();
    void printCourseList() const;
    void printCourse();
    void printAllPrerequisites();
    void buildSemesterPlan();
    const Course* askForCourse(const char* prompt);
    bool requireCatalog() const;

    std::istream& in_;
    std::ostream& out_;
    std::string defaultCatalog_;
    std::optional<Catalog> catalog_;
};

}  // namespace planner
