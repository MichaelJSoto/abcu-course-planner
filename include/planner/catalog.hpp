// ============================================================================
// catalog.hpp
// Programmer: Michael Soto
// Date: November 18, 2026
// Version: 2.0.0
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
// Origin: loadCourses and validatePrerequisites in ProjectTwo.cpp (CS 300 Project Two).
//
// Intent:
//   Turn catalog text into a Catalog: read the CSV records, build the course tree, and check
//   that every prerequisite names a course in the file.
//
// Decision:
//   Loading returns a new Catalog inside a LoadResult instead of filling a tree the caller
//   already owns. The caller decides what to do with a failed load, and every problem comes
//   back as data (a line number and a message) rather than being printed from deep inside
//   the loader, so the tests can check each message exactly.
// ============================================================================
#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "planner/course_tree.hpp"

namespace planner {

/// One problem found while loading, tied to a line of the file (0 means the whole file).
struct LoadIssue {
    std::size_t line = 0;
    std::string message;
};

/// A loaded course catalog. It cannot be changed after loading.
class Catalog {
public:
    /// Wraps a finished tree; called by the loader once every check has passed.
    Catalog(CourseTree courses, std::string source)
        : courses_(std::move(courses)), source_(std::move(source)) {}

    /// The courses, in a tree ordered by course number.
    const CourseTree& courses() const noexcept { return courses_; }

    /// Number of courses: O(1).
    std::size_t size() const noexcept { return courses_.size(); }

    /// Finds a course by its uppercase number in O(log n); nullptr if absent.
    const Course* find(std::string_view number) const { return courses_.find(number); }

    /// The file name the catalog was loaded from.
    const std::string& source() const noexcept { return source_; }

private:
    CourseTree courses_;
    std::string source_;
};

/// The outcome of a load: a catalog when it succeeded, plus every error and warning found.
struct LoadResult {
    std::optional<Catalog> catalog;
    std::vector<LoadIssue> errors;    ///< Any error means no catalog.
    std::vector<LoadIssue> warnings;  ///< Problems that were worked around.

    /// True when the load produced a catalog.
    bool ok() const noexcept { return catalog.has_value(); }
};

/// Builds a catalog from CSV text in memory. sourceName is only used for messages.
///
/// File format, one course per line: courseNumber,title,prerequisite1,prerequisite2,...
/// Runs in O(n log n) for n courses: each insertion into the AVL tree is O(log n).
LoadResult parseCatalog(std::string_view text, std::string sourceName);

/// Reads a catalog file from disk and parses it with parseCatalog.
LoadResult loadCatalogFile(const std::string& path);

}  // namespace planner
