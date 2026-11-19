// ============================================================================
// semester_plan.hpp
// Programmer: Michael Soto
// Date: November 18, 2026
// Version: 2.3.0
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
//
// Intent:
//   Answer the question CS 300 left open: which courses should a student take in which
//   term, given a limit on courses per term and the courses already completed.
//
// Decision:
//   Finding the fewest terms under a per-term limit is NP-complete in general (Ullman,
//   1975), so an exact answer would take exponential time on a real catalog. The planner
//   instead runs Kahn's topological sort with a priority queue that always takes the course
//   with the longest chain still waiting on it, a greedy rule in the family of Hu's (1961)
//   level schedule. It runs in O(V log V + E). Ties between equally long chains go to the
//   course that unlocks more courses: on the same 216,000 random catalogs, that rule lost a
//   term to the optimum 48 times, against 165 times for breaking ties by course number, and
//   never by more than one term (docs/evidence/plan_quality.json). To be honest about the
//   trade-off, every plan also reports a lower bound that no plan can beat: the longer of
//   (remaining courses / limit, rounded up) and the longest remaining chain. When the plan
//   meets that bound, it is provably the shortest possible. A small exact search is kept for
//   testing and measuring the greedy rule, never for advising.
// ============================================================================
#pragma once

#include <cstddef>
#include <vector>

#include "planner/graph.hpp"

namespace planner {

/// How the planner chooses between two available courses whose remaining chains are equally
/// long. MostUnlocks is the default; ByNumber is kept so the benchmark can measure both.
enum class TieBreak {
    MostUnlocks,  ///< the course more other courses directly require, then the lower number
    ByNumber,     ///< the lower course number
};

/// A term-by-term plan for the courses a student still has to take.
struct SemesterPlan {
    /// Courses in each term, in priority order within the term.
    std::vector<std::vector<PrerequisiteGraph::Id>> terms;
    /// Courses counted as done: the ones given as completed plus all of their prerequisites.
    std::vector<PrerequisiteGraph::Id> alreadyDone;
    /// Courses still to take (the sum of all term sizes).
    std::size_t remaining = 0;
    /// Courses in the longest chain among the remaining courses.
    std::size_t longestChain = 0;
    /// No plan with the same limit can use fewer terms than this.
    std::size_t lowerBound = 0;

    /// True when the plan uses exactly lowerBound terms, so no shorter plan exists.
    bool provablyShortest() const noexcept { return terms.size() == lowerBound; }
};

/// Plans the remaining courses in terms of at most maxPerTerm courses each.
///
/// Courses in 'completed' and everything they require count as done. Within the courses
/// still to take, a course becomes available the term after its last prerequisite; each term
/// takes up to maxPerTerm available courses, longest remaining chain first, ties settled by
/// 'tieBreak' and then by lower course number, so the same input always gives the same plan.
/// Requires a loop-free graph (throws std::logic_error on a loop) and maxPerTerm of at least
/// 1 (throws std::invalid_argument otherwise).
/// Time O(V log V + E): every course enters and leaves the priority queue once, and every
/// prerequisite link is looked at once.
SemesterPlan planSemesters(const PrerequisiteGraph& graph, std::size_t maxPerTerm,
                           const std::vector<PrerequisiteGraph::Id>& completed = {},
                           TieBreak tieBreak = TieBreak::MostUnlocks);

/// The true fewest terms for the whole graph, found by breadth-first search over every set of
/// completed courses. Exponential (at most 2^V states), so it accepts at most 16 courses and
/// throws std::invalid_argument above that. Used only to measure how close planSemesters
/// comes to the optimum on small catalogs.
std::size_t exactShortestPlanLength(const PrerequisiteGraph& graph, std::size_t maxPerTerm);

}  // namespace planner
