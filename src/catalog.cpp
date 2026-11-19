// ============================================================================
// catalog.cpp
// Programmer: Michael Soto
// Date: November 18, 2026
// Version: 2.0.0
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
// Origin: loadCourses and validatePrerequisites in ProjectTwo.cpp (CS 300 Project Two).
//
// Intent:
//   Implement catalog loading: CSV records become courses in the tree, then every
//   prerequisite is checked against the finished tree.
//
// Decision:
//   Prerequisites are still checked in a second pass after the whole file is read, because
//   a course may list a prerequisite defined on a later line (the CS 300 reason). The rules
//   for each line match CS 300 for now; stricter validation comes in its own change.
// ============================================================================
#include "planner/catalog.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>

#include "planner/csv.hpp"
#include "planner/text.hpp"

namespace planner {

namespace {

// True when every field of the record is empty or whitespace (a blank line).
bool isBlankRecord(const CsvRecord& record) {
    return std::all_of(record.fields.begin(), record.fields.end(),
                       [](const std::string& field) { return trim(field).empty(); });
}

}  // namespace

LoadResult parseCatalog(std::string_view text, std::string sourceName) {
    LoadResult result;
    const CsvResult csv = parseCsv(text);
    if (csv.error) {
        result.errors.push_back({csv.error->line, csv.error->message});
        return result;
    }

    CourseTree courses;
    for (const CsvRecord& record : csv.records) {
        if (isBlankRecord(record)) {
            continue;
        }
        // A valid line needs at least a course number and a title.
        if (record.fields.size() < 2) {
            result.warnings.push_back({record.line, "has fewer than two values and was skipped"});
            continue;
        }
        Course course;
        course.number = toUpper(trim(record.fields[0]));
        course.title = trim(record.fields[1]);
        course.line = record.line;
        // Any remaining fields are prerequisites. Empty fields (from trailing commas such
        // as "MATH201,Discrete Mathematics,,") are skipped so they never become blanks.
        for (std::size_t i = 2; i < record.fields.size(); ++i) {
            std::string prerequisite = toUpper(trim(record.fields[i]));
            if (!prerequisite.empty()) {
                course.prerequisites.push_back(std::move(prerequisite));
            }
        }
        courses.insert(std::move(course));
    }

    // Every prerequisite must name a course in the file.
    courses.forEachInOrder([&](const Course& course) {
        for (const std::string& prerequisite : course.prerequisites) {
            if (courses.find(prerequisite) == nullptr) {
                result.errors.push_back({course.line, "lists prerequisite " + prerequisite +
                                                          " for " + course.number +
                                                          ", which is not a course in the file"});
            }
        }
    });
    if (!result.errors.empty()) {
        return result;
    }
    result.catalog.emplace(std::move(courses), std::move(sourceName));
    return result;
}

LoadResult loadCatalogFile(const std::string& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file.is_open()) {
        LoadResult result;
        result.errors.push_back({0, "could not open the file " + path});
        return result;
    }
    std::ostringstream buffer;
    buffer << file.rdbuf();
    return parseCatalog(buffer.str(), path);
}

}  // namespace planner
