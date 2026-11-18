// ============================================================================
// catalog.hpp
// Programmer: Michael Soto
// Date: November 18, 2026
// Version: 2.4.1
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
// Origin: loadCourses and validatePrerequisites in ProjectTwo.cpp (CS 300 Project Two).
//
// Intent:
//   Turn catalog text into a Catalog only when every line passes validation: read the CSV
//   records, check each value, build the course tree, and check that every prerequisite
//   names a course in the file.
//
// Decision:
//   Loading returns a new Catalog inside a LoadResult instead of filling a tree the caller
//   already owns, so a failed load can never damage the catalog in use (code review finding
//   A8). The catalog file is treated as untrusted input: any error refuses the whole file,
//   and every problem is collected with its line number, so an advisor fixes the file in one
//   pass instead of one error at a time. Size limits bound the memory and time a damaged or
//   hostile file can cost. A catalog with a prerequisite loop is refused too, since no
//   student could ever finish it, and an accepted catalog carries its prerequisite graph
//   and chain depths, computed once at load so every later question is cheap.
// ============================================================================
#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "planner/course_tree.hpp"
#include "planner/graph.hpp"

namespace planner {

/// One problem found while loading, tied to a line of the file (0 means the whole file).
struct LoadIssue {
    /// Line of the catalog file (1-based), or 0 for a problem with the whole file.
    std::size_t line = 0;
    /// What is wrong, phrased to follow "line N", for example "has no course number".
    std::string message;
};

/// Bounds on what a catalog file may contain. The defaults fit a whole university catalog
/// with room to spare while keeping a damaged file from costing much memory or time.
struct LoadLimits {
    std::uintmax_t maxFileBytes = 1024 * 1024;  ///< 1 MiB.
    std::size_t maxCourses = 5000;
    std::size_t maxRecordBytes = 1024;  ///< Longest line, in bytes.
    std::size_t maxTitleBytes = 120;
    std::size_t maxPrerequisites = 12;  ///< Per course.
};

/// A loaded course catalog. It cannot be changed after loading.
class Catalog {
public:
    /// Wraps a finished tree and its loop-free graph; called by the loader once every check
    /// has passed. Computes every course's chain depth once, in O(V + E).
    Catalog(CourseTree courses, PrerequisiteGraph graph, std::string source)
        : courses_(std::move(courses)),
          graph_(std::move(graph)),
          depths_(graph_.chainDepths()),
          source_(std::move(source)) {}

    /// The courses, in a tree ordered by course number.
    const CourseTree& courses() const noexcept { return courses_; }

    /// Number of courses: O(1).
    std::size_t size() const noexcept { return courses_.size(); }

    /// Finds a course by its uppercase number in O(log n); nullptr if absent.
    const Course* find(std::string_view number) const { return courses_.find(number); }

    /// The prerequisite graph, with vertices in course-number order.
    const PrerequisiteGraph& graph() const noexcept { return graph_; }

    /// Chain depth of every vertex (see PrerequisiteGraph::chainDepths).
    const std::vector<std::size_t>& depths() const noexcept { return depths_; }

    /// The file name the catalog was loaded from.
    const std::string& source() const noexcept { return source_; }

private:
    CourseTree courses_;
    PrerequisiteGraph graph_;
    std::vector<std::size_t> depths_;
    std::string source_;
};

/// The outcome of a load: a catalog when it succeeded, plus every error and warning found.
struct LoadResult {
    std::optional<Catalog> catalog;
    std::vector<LoadIssue> errors;    ///< Any error means no catalog. Sorted by line.
    std::vector<LoadIssue> warnings;  ///< Problems that were worked around. Sorted by line.

    /// True when the load produced a catalog.
    bool ok() const noexcept { return catalog.has_value(); }
};

/// Builds a catalog from CSV text in memory. sourceName is only used for messages.
///
/// File format, one course per line: courseNumber,title,prerequisite1,prerequisite2,...
/// A course number is 2 to 4 letters and 3 digits (case is ignored). The catalog is refused
/// when any line has a missing or malformed number, a missing, overlong or unsafe title, a
/// malformed or self-referencing prerequisite, too many prerequisites, or a number already
/// used on an earlier line, or when a prerequisite names no course in the file. A repeated
/// prerequisite on one line is a warning and is listed once. A prerequisite loop refuses
/// the file, and the message names every course in the loop.
/// Runs in O(n log n) for n courses: each AVL insertion and lookup is O(log n).
LoadResult parseCatalog(std::string_view text, std::string sourceName,
                        const LoadLimits& limits = {});

/// Reads a catalog file from disk, refusing it before parsing if it is larger than
/// limits.maxFileBytes, and parses it with parseCatalog.
LoadResult loadCatalogFile(const std::string& path, const LoadLimits& limits = {});

}  // namespace planner
