// ============================================================================
// graph.hpp
// Programmer: Michael Soto
// Date: December 1, 2026
// Version: 2.4.3
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
//
// Intent:
//   Model the catalog's prerequisites as a directed graph so the planner can answer the
//   questions an advisor actually asks: can this catalog be finished at all, what must a
//   student take before a course, and what is the longest chain standing in the way.
//
// Decision:
//   Courses become vertices numbered 0 to V - 1 in course-number order, and each course
//   keeps two adjacency lists: the courses it requires and the courses it unlocks. Adjacency
//   lists use O(V + E) memory, where a matrix would use O(V^2) for a graph this sparse (a
//   course has a handful of prerequisites, not hundreds). Every traversal uses an explicit
//   stack instead of recursion, so a very long chain cannot overflow the call stack. CS 300
//   showed only direct prerequisites and never looked for loops (code review findings A1
//   and A6).
// ============================================================================
#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include "planner/course_tree.hpp"

namespace planner {

/// The prerequisite graph of a catalog. An edge runs from a course to each course it requires.
class PrerequisiteGraph {
public:
    /// Vertex number of a course: its position in course-number order.
    using Id = std::size_t;

    /// An empty graph, with no courses and no links. It lets a caller declare a graph and
    /// assign the built one later, as the graph benchmark does when it times the build.
    PrerequisiteGraph() = default;

    /// Builds both adjacency lists from the tree in O(V + E) expected time. A prerequisite
    /// that names no course in the tree is skipped; the loader refuses such catalogs first.
    explicit PrerequisiteGraph(const CourseTree& courses);

    /// Number of courses (V).
    std::size_t courseCount() const noexcept { return numbers_.size(); }

    /// Number of prerequisite links (E).
    std::size_t edgeCount() const noexcept { return edges_; }

    /// The vertex for a course number, in O(1) expected time; nullopt if absent.
    std::optional<Id> idOf(std::string_view number) const;

    /// The course number of a vertex. This accessor and the two below check the id and throw
    /// std::out_of_range for one outside the graph instead of reading past the end.
    const std::string& numberOf(Id id) const { return numbers_.at(id); }

    /// Courses this course requires directly, in the order the file listed them.
    const std::vector<Id>& prerequisitesOf(Id id) const { return requires_.at(id); }

    /// Courses that list this course as a direct prerequisite, in course-number order.
    const std::vector<Id>& unlocksOf(Id id) const { return unlocks_.at(id); }

    /// Finds a prerequisite loop with a three-color depth-first search in O(V + E).
    ///
    /// White means not yet visited, gray means on the current search path, black means
    /// finished. Reaching a gray course again means the path has come back to itself. The
    /// result lists the loop in "requires" order and repeats its first course at the end,
    /// for example {CSCI200, CSCI300, CSCI200}. nullopt means the graph has no loop.
    std::optional<std::vector<Id>> findCycle() const;

    /// For every course, the number of courses in the longest prerequisite chain that ends
    /// at it, counting the course itself (1 for a course with no prerequisites). This is
    /// also the earliest term the course can be taken in. Memoized depth-first search:
    /// each course's answer is computed once and reused by every course that needs it, so
    /// the whole table costs O(V + E). Requires a graph with no loop (throws
    /// std::logic_error on one rather than searching forever).
    std::vector<std::size_t> chainDepths() const;

    /// For every course, the number of courses in the longest chain that starts at it and
    /// runs through the courses waiting on it, counting the course itself. This is how many
    /// terms remain from the moment the course is taken, so the semester planner schedules
    /// the highest first. Same memoized search as chainDepths(), following unlock edges.
    std::vector<std::size_t> chainHeights() const;

    /// Every course a student must finish before 'course', directly or through other
    /// courses, in O(V + E). Each course is expanded once, however many paths lead to it, so
    /// shared prerequisites cost nothing extra; naive recursion would re-expand them on every
    /// path. Returned in an order a student could take them: by chain depth, then number.
    std::vector<Id> allPrerequisites(Id course, const std::vector<std::size_t>& depths) const;

    /// The longest prerequisite chain ending at 'course', first course first, using the depth
    /// table from chainDepths(). Ties go to the lower course number. O(V + E) at most.
    std::vector<Id> longestChainTo(Id course, const std::vector<std::size_t>& depths) const;

private:
    std::vector<std::string> numbers_;         // vertex -> course number (sorted)
    std::unordered_map<std::string, Id> ids_;  // course number -> vertex
    std::vector<std::vector<Id>> requires_;    // vertex -> its direct prerequisites
    std::vector<std::vector<Id>> unlocks_;     // vertex -> courses that require it
    std::size_t edges_ = 0;
};

}  // namespace planner
