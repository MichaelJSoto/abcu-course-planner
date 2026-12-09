// ============================================================================
// menu.cpp
// Programmer: Michael Soto
// Date: November 22, 2026
// Version: 2.4.4
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
// Origin: displayMenu, printCourseList, printCourse and main in ProjectTwo.cpp (CS 300).
//
// Intent:
//   Implement the menu loop and the advising options declared in menu.hpp.
//
// Decision:
//   Input is still read a whole line at a time with getline and compared as text (the
//   CS 300 choice), which avoids the classic "cin >> int" failure state where a typed letter
//   leaves the stream in error mode and spins the menu forever. A failed load leaves the
//   catalog in use untouched (code review finding A8), and text the advisor typed is only
//   echoed back after it passes the same safety check as the catalog.
// ============================================================================
#include "planner/menu.hpp"

#include <algorithm>
#include <istream>
#include <optional>
#include <ostream>
#include <utility>
#include <vector>

#include "planner/semester_plan.hpp"
#include "planner/text.hpp"

namespace planner {

namespace {

// At most this many errors are printed for one load, so a badly damaged file cannot bury
// the menu; the count of the rest is printed instead.
constexpr std::size_t kMaxShownIssues = 20;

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
    MenuChoice::LoadCatalog,           MenuChoice::PrintCourseList,   MenuChoice::PrintCourse,
    MenuChoice::PrintAllPrerequisites, MenuChoice::BuildSemesterPlan, MenuChoice::Exit,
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

// The per-term limit offered for a semester plan, and the default when Enter is pressed.
constexpr std::size_t kMaxCoursesPerTerm = 6;
constexpr std::size_t kDefaultCoursesPerTerm = 3;

// Prints up to kMaxShownIssues issues and a count of any that were not shown.
void printIssues(std::ostream& out, const char* label, const std::vector<LoadIssue>& issues) {
    const std::size_t shown = std::min(issues.size(), kMaxShownIssues);
    for (std::size_t i = 0; i < shown; ++i) {
        printIssue(out, label, issues[i]);
    }
    if (issues.size() > shown) {
        out << "(" << issues.size() - shown << " more not shown.)\n";
    }
}

// True when typed text is short and safe enough to repeat back in a message.
bool isEchoSafe(const std::string& text) {
    return text.size() <= 12 && !describeUnsafeText(text);
}

}  // namespace

// The menu reads from and writes to the streams it is given instead of std::cin and
// std::cout directly, so the tests can drive a whole session with string streams.
Menu::Menu(std::istream& in, std::ostream& out, std::string defaultCatalog)
    : in_(in), out_(out), defaultCatalog_(std::move(defaultCatalog)) {}

// Reads one whole line of input (the CS 300 getline choice). Returns false when input has
// ended, so every caller can stop cleanly instead of looping on a dead stream.
bool Menu::readLine(std::string& line) {
    return static_cast<bool>(std::getline(in_, line));
}

// Print the menu as shown in the Project Two sample output.
void Menu::displayMenu() const {
    out_ << "\n"
         << "   1. Load Data Structure.\n"
         << "   2. Print Course List.\n"
         << "   3. Print Course.\n"
         << "   4. Print All Prerequisites.\n"
         << "   5. Build Semester Plan.\n"
         << "   9. Exit\n"
         << "\n"
         << "What would you like to do? ";
}

// The main loop: show the menu, read one choice, run that option, repeat until option 9
// or the end of input. Menu choices are a named enum, not bare numbers (finding A4).
void Menu::run() {
    out_ << "Welcome to the course planner.\n";
    std::string input;
    while (true) {
        displayMenu();
        if (!readLine(input)) {
            break;  // input ended (for example, piped input ran out): stop cleanly
        }
        // Turn the typed line into a menu choice; anything else gets a polite refusal.
        const std::string text = trim(input);
        const std::optional<MenuChoice> choice = parseChoice(text);
        if (!choice) {
            // The sample's "8 is not a valid option." when the text is safe to repeat.
            out_ << (isEchoSafe(text) ? text : std::string("That")) << " is not a valid option.\n";
            continue;
        }
        // Each option is its own function, so this switch only routes the choice.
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
            case MenuChoice::PrintAllPrerequisites:
                printAllPrerequisites();
                break;
            case MenuChoice::BuildSemesterPlan:
                buildSemesterPlan();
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

    // Load into a new catalog, then report every warning and error the loader found.
    LoadResult result = loadCatalogFile(fileName);
    printIssues(out_, "Warning", result.warnings);
    printIssues(out_, "Error", result.errors);
    if (!result.ok()) {
        out_ << "The data could not be loaded. Please check the file and try again.\n";
        if (catalog_) {
            // The new file was parsed into a separate catalog, so the one in use is intact.
            out_ << "The catalog already loaded is still in use (" << catalog_->size()
                 << " courses).\n";
        }
        return;
    }
    catalog_ = std::move(result.catalog);        // swap in only after the whole file passed
    const std::size_t count = catalog_->size();  // O(1): the tree keeps a running count
    out_ << "Courses loaded successfully. " << count << (count == 1 ? " course" : " courses")
         << " read.\n";
}

// Options 2 to 5 need a catalog; say so instead of printing nothing.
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
    // CS 300 printed "Here is a sample schedule" above an alphabetical list (finding A2);
    // option 5 now builds a real schedule, so this heading says what the list is.
    out_ << "Here is the course list, in alphanumeric order:\n\n";
    catalog_->courses().forEachInOrder(
        [this](const Course& course) { out_ << course.number << ", " << course.title << "\n"; });
}

// Asks for a course number and returns the course, or prints why not and returns nullptr.
// The input is checked against the course-number pattern before any lookup, so a typed
// escape sequence is never echoed back to the terminal.
const Course* Menu::askForCourse(const char* prompt) {
    out_ << prompt;
    std::string input;
    readLine(input);
    // Course numbers are stored in capitals, so "csci200" finds CSCI200.
    const std::string number = toUpper(trim(input));
    if (!isCourseNumber(number)) {
        out_ << "That is not a course number. Enter letters and three digits, such as CSCI200.\n";
        return nullptr;
    }
    // Only a well-formed number reaches the tree lookup.
    const Course* course = catalog_->find(number);
    if (course == nullptr) {
        out_ << "Course " << number << " was not found.\n";
    }
    return course;
}

// Option 3: print one course's title and each prerequisite's number and title. The lookup
// ignores case because the input is uppercased before searching, and each lookup is
// O(log n) in the AVL tree.
void Menu::printCourse() {
    if (!requireCatalog()) {
        return;
    }
    const Course* course = askForCourse("What course do you want to know about? ");
    if (course == nullptr) {
        return;
    }
    // The course itself, then its direct prerequisites, or "none".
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

// Option 4: every course a student must finish first, directly or through other courses,
// listed in an order they could be taken, then the longest chain, which sets the fewest
// terms the course can possibly take. Both come from the prerequisite graph in O(V + E).
void Menu::printAllPrerequisites() {
    if (!requireCatalog()) {
        return;
    }
    const Course* course = askForCourse("What course do you want the full prerequisite list for? ");
    if (course == nullptr) {
        return;
    }
    // The graph and each course's depth were built once, when the catalog loaded.
    const PrerequisiteGraph& graph = catalog_->graph();
    const std::vector<std::size_t>& depths = catalog_->depths();
    const PrerequisiteGraph::Id id = *graph.idOf(course->number);
    out_ << course->number << ", " << course->title << "\n";

    // Every course reachable backward from this one, sorted so each comes after its own needs.
    const std::vector<PrerequisiteGraph::Id> before = graph.allPrerequisites(id, depths);
    if (before.empty()) {
        out_ << "No prerequisites: a student can take it in any term.\n";
        return;
    }
    out_ << "Every course a student must finish first, in an order they can be taken ("
         << before.size() << (before.size() == 1 ? " course" : " courses") << "):\n";
    // Print each one with its title, looked up in the tree by number.
    for (const PrerequisiteGraph::Id need : before) {
        const Course* required = catalog_->find(graph.numberOf(need));
        out_ << "  " << required->number << ", " << required->title << "\n";
    }

    // The longest chain of prerequisites ending at this course, printed as A -> B -> C.
    const std::vector<PrerequisiteGraph::Id> chain = graph.longestChainTo(id, depths);
    out_ << "Longest chain (" << chain.size() << " courses, so at least " << chain.size()
         << " terms): ";
    for (std::size_t i = 0; i < chain.size(); ++i) {
        out_ << (i == 0 ? "" : " -> ") << graph.numberOf(chain[i]);
    }
    out_ << "\n";
}

// Option 5: a term-by-term plan. Asks for the per-term limit and any completed courses,
// checks both before planning, then prints each term and how the plan compares with the
// lower bound, so the advisor knows whether a shorter plan could exist.
void Menu::buildSemesterPlan() {
    if (!requireCatalog()) {
        return;
    }
    const PrerequisiteGraph& graph = catalog_->graph();

    // Ask for the per-term limit; an empty answer keeps the default.
    out_ << "Most courses per term (1 to " << kMaxCoursesPerTerm << ", press Enter for "
         << kDefaultCoursesPerTerm << "): ";
    std::string input;
    readLine(input);
    input = trim(input);
    std::size_t perTerm = kDefaultCoursesPerTerm;
    if (!input.empty()) {
        // Accept only a single digit from 1 to the maximum; anything else stops here.
        const bool oneDigit = input.size() == 1 && input[0] >= '1' && input[0] <= '9';
        perTerm = oneDigit ? static_cast<std::size_t>(input[0] - '0') : 0;
        if (perTerm == 0 || perTerm > kMaxCoursesPerTerm) {
            out_ << "That is not a number from 1 to " << kMaxCoursesPerTerm << ".\n";
            return;
        }
    }

    out_ << "Courses already completed, separated by commas (press Enter for none): ";
    readLine(input);
    // Split the completed courses on commas by hand; each one must be a real course
    // number in this catalog before the plan is built.
    std::vector<PrerequisiteGraph::Id> completed;
    std::string part;
    for (std::size_t start = 0; start <= input.size();) {
        // Take the text up to the next comma (or the end), and skip empty pieces such as ",,".
        const std::size_t comma = std::min(input.find(',', start), input.size());
        part = toUpper(trim(input.substr(start, comma - start)));
        start = comma + 1;
        if (part.empty()) {
            continue;
        }
        // Each piece must look like a course number and exist in this catalog.
        if (!isCourseNumber(part)) {
            out_ << "One of the completed courses is not a course number. Enter letters and three "
                    "digits, such as CSCI200.\n";
            return;
        }
        const std::optional<PrerequisiteGraph::Id> id = graph.idOf(part);
        if (!id) {
            out_ << "Course " << part << " was not found.\n";
            return;
        }
        completed.push_back(*id);
    }

    // Build the plan, then print what was counted as done, each term, and the bound check.
    const SemesterPlan plan = planSemesters(graph, perTerm, completed);
    if (!plan.alreadyDone.empty()) {
        out_ << "Counted as completed, with their prerequisites (" << plan.alreadyDone.size()
             << "): ";
        for (std::size_t i = 0; i < plan.alreadyDone.size(); ++i) {
            out_ << (i == 0 ? "" : ", ") << graph.numberOf(plan.alreadyDone[i]);
        }
        out_ << "\n";
    }
    // Nothing left to plan means every course is done.
    if (plan.remaining == 0) {
        out_ << "Every course in the catalog is already completed.\n";
        return;
    }
    out_ << "Semester plan, at most " << perTerm << (perTerm == 1 ? " course" : " courses")
         << " per term:\n";
    // Each term, numbered from 1, with its courses' numbers and titles.
    for (std::size_t t = 0; t < plan.terms.size(); ++t) {
        out_ << "Term " << t + 1 << "\n";
        for (const PrerequisiteGraph::Id id : plan.terms[t]) {
            const Course* course = catalog_->find(graph.numberOf(id));
            out_ << "  " << course->number << ", " << course->title << "\n";
        }
    }
    // Totals, then whether the plan matches the lower bound or how far above it it might be.
    out_ << plan.remaining << (plan.remaining == 1 ? " course" : " courses") << " in "
         << plan.terms.size() << (plan.terms.size() == 1 ? " term" : " terms") << ". ";
    if (plan.provablyShortest()) {
        out_ << "No plan can use fewer than " << plan.lowerBound
             << " terms, so this plan is the shortest possible.\n";
    } else {
        out_ << "No plan can use fewer than " << plan.lowerBound << " terms, so this plan is at "
             << "most " << plan.terms.size() - plan.lowerBound
             << (plan.terms.size() - plan.lowerBound == 1 ? " term" : " terms")
             << " longer than the best one.\n";
    }
}

}  // namespace planner
