// ============================================================================
// catalog.cpp
// Programmer: Michael Soto
// Date: November 22, 2026
// Version: 2.4.2
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
// Origin: loadCourses and validatePrerequisites in ProjectTwo.cpp (CS 300 Project Two).
//
// Intent:
//   Implement catalog loading: validate every CSV record, build the tree from the valid
//   ones, then check every prerequisite against the finished tree.
//
// Decision:
//   Validation keeps going after the first error so the advisor sees every problem at once,
//   but nothing is ever returned as a catalog unless the error list is empty. Prerequisites
//   are still checked in a second pass after the whole file is read, because a course may
//   list a prerequisite defined on a later line (the CS 300 reason). A value is only echoed
//   in a message after it has passed the safety check, so an error message can never carry
//   an escape sequence to the terminal either. The loop check runs last, on a graph built
//   only from courses that passed every other check, and reports the loop it finds course
//   by course (code review finding A6).
// ============================================================================
#include "planner/catalog.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <system_error>
#include <unordered_set>

#include "planner/csv.hpp"
#include "planner/text.hpp"

namespace planner {

namespace {

// True when every field of the record is empty or whitespace (a blank line).
bool isBlankRecord(const CsvRecord& record) {
    return std::all_of(record.fields.begin(), record.fields.end(),
                       [](const std::string& field) { return trim(field).empty(); });
}

// Quotes a value for a message only when it is safe and short; otherwise names it vaguely.
std::string showValue(const std::string& value, std::size_t maxLength = 24) {
    if (value.size() > maxLength || describeUnsafeText(value)) {
        return "a value that cannot be shown";
    }
    return "\"" + value + "\"";
}

// Collects the problems found on one line and turns them into LoadIssues.
class LineChecker {
public:
    // Remembers how many errors existed before this line, so passed() can tell whether
    // this line added any without keeping a separate flag.
    LineChecker(std::size_t line, std::vector<LoadIssue>& errors)
        : line_(line), errors_(errors), before_(errors.size()) {}

    // Records one problem. The line number is added here, so callers write only the message.
    void fail(std::string message) { errors_.push_back({line_, std::move(message)}); }
    // Only errors added since this line began count; problems from earlier lines do not.
    bool passed() const { return errors_.size() == before_; }

private:
    std::size_t line_;
    std::vector<LoadIssue>& errors_;
    std::size_t before_;
};

// Validates one record and fills 'course'. Returns false (with errors added) if it fails.
bool readCourse(const CsvRecord& record, const LoadLimits& limits, Course& course,
                LoadResult& result) {
    LineChecker check(record.line, result.errors);
    if (record.fields.size() < 2) {
        check.fail("has a course number but no title");
        return false;
    }

    // Course number: required, and letters then digits (finding A10 accepted an empty one).
    course.line = record.line;
    course.number = toUpper(trim(record.fields[0]));
    if (course.number.empty()) {
        check.fail("has no course number");
    } else if (!isCourseNumber(course.number)) {
        check.fail("has course number " + showValue(course.number) +
                   ", which is not 2 to 4 letters followed by 3 digits");
    }

    // Title: required, bounded, and safe to print.
    course.title = trim(record.fields[1]);
    if (course.title.empty()) {
        check.fail("has no title");
    } else if (const auto unsafe = describeUnsafeText(course.title)) {
        check.fail("has a title that " + *unsafe);
    } else if (course.title.size() > limits.maxTitleBytes) {
        check.fail("has a title longer than " + std::to_string(limits.maxTitleBytes) +
                   " characters");
    }

    // Prerequisites: every remaining non-empty field. Empty fields (from trailing commas
    // such as "MATH201,Discrete Mathematics,,") are skipped so they never become blanks.
    for (std::size_t i = 2; i < record.fields.size(); ++i) {
        std::string prerequisite = toUpper(trim(record.fields[i]));
        if (prerequisite.empty()) {
            continue;
        }
        if (!isCourseNumber(prerequisite)) {
            check.fail("lists prerequisite " + showValue(prerequisite) +
                       ", which is not a course number");
            continue;
        }
        if (prerequisite == course.number) {
            check.fail("lists " + course.number + " as its own prerequisite");
            continue;
        }
        const auto& listed = course.prerequisites;
        if (std::find(listed.begin(), listed.end(), prerequisite) != listed.end()) {
            result.warnings.push_back(
                {record.line, "lists prerequisite " + prerequisite + " twice; it is kept once"});
            continue;
        }
        course.prerequisites.push_back(std::move(prerequisite));
    }
    if (course.prerequisites.size() > limits.maxPrerequisites) {
        check.fail("lists more than " + std::to_string(limits.maxPrerequisites) + " prerequisites");
    }
    return check.passed();
}

// Sort order for problems: by line number. Used with stable_sort, so problems on the same
// line keep the order they were found in.
bool byLine(const LoadIssue& a, const LoadIssue& b) {
    return a.line < b.line;
}

// "CSCI200 requires CSCI300, which requires CSCI200" for the loop {CSCI200, CSCI300, CSCI200}.
std::string describeLoop(const PrerequisiteGraph& graph,
                         const std::vector<PrerequisiteGraph::Id>& loop) {
    std::string text = graph.numberOf(loop.front()) + " requires " + graph.numberOf(loop[1]);
    for (std::size_t i = 2; i < loop.size(); ++i) {
        text += ", which requires " + graph.numberOf(loop[i]);
    }
    return text;
}

}  // namespace

// Turns the text of a catalog file into a Catalog, or into a list of every problem found.
// The steps run cheapest first: CSV structure, then each line, then cross-line checks
// (repeated numbers and missing prerequisites), and the loop check last. Everything is
// O(n log n) for n courses except the loop check, which is O(V + E).
LoadResult parseCatalog(std::string_view text, std::string sourceName, const LoadLimits& limits) {
    LoadResult result;
    CsvLimits csvLimits;
    csvLimits.maxRecordBytes = limits.maxRecordBytes;
    csvLimits.maxFields = limits.maxPrerequisites + 16;  // room for trailing empty fields
    const CsvResult csv = parseCsv(text, csvLimits);
    if (csv.error) {
        result.errors.push_back({csv.error->line, csv.error->message});
        return result;
    }

    CourseTree courses;
    // Numbers of courses that failed validation, so a later course that lists one of them
    // is not also reported as naming a course that is missing from the file.
    std::unordered_set<std::string> rejected;
    for (const CsvRecord& record : csv.records) {
        if (isBlankRecord(record)) {
            continue;
        }
        if (courses.size() == limits.maxCourses) {
            result.errors.push_back({record.line, "goes past the limit of " +
                                                      std::to_string(limits.maxCourses) +
                                                      " courses in one catalog"});
            break;
        }
        Course course;
        if (!readCourse(record, limits, course, result)) {
            if (isCourseNumber(course.number)) {
                rejected.insert(course.number);
            }
            continue;
        }
        // A repeated number is an error, not a silent skip (finding A7): CS 300 kept the
        // first line and dropped the second without a word, revised title and all.
        const std::size_t line = course.line;
        const std::string number = course.number;
        const auto [stored, inserted] = courses.insert(std::move(course));
        if (!inserted) {
            result.errors.push_back({line, "repeats course number " + number +
                                               ", first defined on line " +
                                               std::to_string(stored->line)});
        }
    }

    // Every prerequisite must name a course in the file. Checked after the whole file is
    // read, because a prerequisite may be defined on a later line.
    courses.forEachInOrder([&](const Course& course) {
        for (const std::string& prerequisite : course.prerequisites) {
            if (courses.find(prerequisite) == nullptr && rejected.count(prerequisite) == 0) {
                result.errors.push_back({course.line, "lists prerequisite " + prerequisite +
                                                          " for " + course.number +
                                                          ", which is not a course in the file"});
            }
        }
    });
    if (courses.empty() && result.errors.empty()) {
        result.errors.push_back({0, "the file has no courses"});
    }

    std::stable_sort(result.errors.begin(), result.errors.end(), byLine);
    std::stable_sort(result.warnings.begin(), result.warnings.end(), byLine);
    if (!result.errors.empty()) {
        return result;  // refuse the whole file: no partial catalog is ever returned
    }

    // A prerequisite loop means no student could ever finish those courses (finding A6).
    PrerequisiteGraph graph(courses);
    if (const auto loop = graph.findCycle()) {
        const Course* first = courses.find(graph.numberOf(loop->front()));
        result.errors.push_back(
            {first->line, "starts a prerequisite loop: " + describeLoop(graph, *loop) +
                              ", so no student could finish these courses"});
        return result;
    }
    result.catalog.emplace(std::move(courses), std::move(graph), std::move(sourceName));
    return result;
}

// Reads a catalog file from disk and hands its text to parseCatalog. The size is checked
// before reading and again after, so a huge file is refused without filling memory.
LoadResult loadCatalogFile(const std::string& path, const LoadLimits& limits) {
    LoadResult result;
    std::error_code error;
    if (!std::filesystem::is_regular_file(path, error)) {
        result.errors.push_back({0, "could not open the file " + showValue(path, 260)});
        return result;
    }
    const std::uintmax_t size = std::filesystem::file_size(path, error);
    if (!error && size > limits.maxFileBytes) {
        result.errors.push_back({0, "the file is " + std::to_string(size) +
                                        " bytes, over the limit of " +
                                        std::to_string(limits.maxFileBytes) + " bytes"});
        return result;
    }
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        result.errors.push_back({0, "could not open the file " + showValue(path, 260)});
        return result;
    }
    // Read at most one byte past the limit, in case the file grew after the size check.
    std::string text(static_cast<std::size_t>(limits.maxFileBytes) + 1, '\0');
    file.read(text.data(), static_cast<std::streamsize>(text.size()));
    text.resize(static_cast<std::size_t>(file.gcount()));
    if (text.size() > limits.maxFileBytes) {
        result.errors.push_back(
            {0, "the file is over the limit of " + std::to_string(limits.maxFileBytes) + " bytes"});
        return result;
    }
    return parseCatalog(text, path, limits);
}

}  // namespace planner
