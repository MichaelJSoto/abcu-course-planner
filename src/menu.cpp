// ============================================================================
// menu.cpp
// Programmer: Michael Soto
// Date: November 18, 2026
// Version: 2.0.0
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
// Origin: displayMenu, printCourseList, printCourse and main in ProjectTwo.cpp (CS 300).
//
// Intent:
//   Implement the menu loop and the three advising options declared in menu.hpp.
//
// Decision:
//   Input is still read a whole line at a time with getline and compared as text (the
//   CS 300 choice), which avoids the classic "cin >> int" failure state where a typed letter
//   leaves the stream in error mode and spins the menu forever.
// ============================================================================
#include "planner/menu.hpp"

#include <istream>
#include <optional>
#include <ostream>
#include <utility>

#include "planner/text.hpp"

namespace planner {

namespace {

// Writes one load problem as "Error: line N ..." or "Error: ..." for whole-file problems.
void printIssue(std::ostream& out, const char* label, const LoadIssue& issue) {
    out << label << ": ";
    if (issue.line > 0) {
        out << "line " << issue.line << ' ';
    }
    out << issue.message << ".\n";
}

// Every menu option, in the order the menu lists them.
constexpr MenuChoice kChoices[] = {
    MenuChoice::LoadCatalog,
    MenuChoice::PrintCourseList,
    MenuChoice::PrintCourse,
    MenuChoice::Exit,
};

// Maps the advisor's text ("1", "2", ...) to a menu option; nullopt for anything else.
std::optional<MenuChoice> parseChoice(const std::string& text) {
    for (const MenuChoice choice : kChoices) {
        if (text == std::to_string(static_cast<int>(choice))) {
            return choice;
        }
    }
    return std::nullopt;
}

}  // namespace

Menu::Menu(std::istream& in, std::ostream& out, std::string defaultCatalog)
    : in_(in), out_(out), defaultCatalog_(std::move(defaultCatalog)) {}

bool Menu::readLine(std::string& line) {
    return static_cast<bool>(std::getline(in_, line));
}

// Print the menu as shown in the Project Two sample output.
void Menu::displayMenu() const {
    out_ << "\n"
         << "   1. Load Data Structure.\n"
         << "   2. Print Course List.\n"
         << "   3. Print Course.\n"
         << "   9. Exit\n"
         << "\n"
         << "What would you like to do? ";
}

void Menu::run() {
    out_ << "Welcome to the course planner.\n";
    std::string input;
    while (true) {
        displayMenu();
        if (!readLine(input)) {
            break;  // input ended (for example, piped input ran out): stop cleanly
        }
        const std::string text = trim(input);
        const std::optional<MenuChoice> choice = parseChoice(text);
        if (!choice) {
            out_ << text << " is not a valid option.\n";  // the sample's "8 is not a valid option."
            continue;
        }
        switch (*choice) {
            case MenuChoice::LoadCatalog:
                loadCatalog();
                break;
            case MenuChoice::PrintCourseList:
                printCourseList();
                break;
            case MenuChoice::PrintCourse:
                printCourse();
                break;
            case MenuChoice::Exit:
                out_ << "Thank you for using the course planner!\n";
                return;
        }
    }
}

// Option 1: prompt for a file name; pressing Enter loads the default catalog.
void Menu::loadCatalog() {
    out_ << "Enter the file name to load (press Enter for \"" << defaultCatalog_ << "\"): ";
    std::string fileName;
    readLine(fileName);  // at end of input this stays empty, which picks the default
    fileName = trim(fileName);
    if (fileName.empty()) {
        fileName = defaultCatalog_;
    }

    LoadResult result = loadCatalogFile(fileName);
    for (const LoadIssue& warning : result.warnings) {
        printIssue(out_, "Warning", warning);
    }
    for (const LoadIssue& error : result.errors) {
        printIssue(out_, "Error", error);
    }
    if (!result.ok()) {
        catalog_.reset();
        out_ << "The data could not be loaded. Please check the file and try again.\n";
        return;
    }
    catalog_ = std::move(result.catalog);
    const std::size_t count = catalog_->size();  // O(1): the tree keeps a running count
    out_ << "Courses loaded successfully. " << count << (count == 1 ? " course" : " courses")
         << " read.\n";
}

// Options 2 and 3 need a catalog; say so instead of printing nothing.
bool Menu::requireCatalog() const {
    if (catalog_) {
        return true;
    }
    out_ << "Please load the data first by choosing option 1.\n";
    return false;
}

// Option 2: print the whole catalog in alphanumeric order. The in-order walk of the tree
// already visits courses from lowest to highest number, so there is no separate sort step.
void Menu::printCourseList() const {
    if (!requireCatalog()) {
        return;
    }
    out_ << "Here is a sample schedule:\n\n";
    catalog_->courses().forEachInOrder(
        [this](const Course& course) { out_ << course.number << ", " << course.title << "\n"; });
}

// Option 3: print one course's title and each prerequisite's number and title. The lookup
// ignores case because the input is uppercased before searching.
void Menu::printCourse() {
    if (!requireCatalog()) {
        return;
    }
    out_ << "What course do you want to know about? ";
    std::string input;
    readLine(input);
    const std::string number = toUpper(trim(input));
    const Course* course = catalog_->find(number);
    if (course == nullptr) {
        out_ << "Course " << number << " was not found.\n";
        return;
    }
    out_ << course->number << ", " << course->title << "\n";
    if (course->prerequisites.empty()) {
        out_ << "Prerequisites: none\n";
        return;
    }
    out_ << "Prerequisites:\n";
    for (const std::string& prerequisite : course->prerequisites) {
        const Course* required = catalog_->find(prerequisite);
        // The loader guarantees every prerequisite exists, so required is never null here.
        out_ << "  " << prerequisite << ", " << (required ? required->title : "") << "\n";
    }
}

}  // namespace planner
