// ============================================================================
// semester_plan.cpp
// Programmer: Michael Soto
// Date: November 22, 2026
// Version: 2.4.2
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
//
// Intent:
//   Implement the greedy semester planner and the exact search used to measure it.
//
// Decision:
//   Courses that become available during a term are held back until the term ends, because
//   a student cannot take a course in the same term as its prerequisite. The exact search
//   only ever fills a term completely when it can: leaving a seat empty while a course is
//   available never shortens a plan, since that course could move into the seat without
//   delaying anything. That one fact keeps the search small enough to run in tests.
// ============================================================================
#include "planner/semester_plan.hpp"

#include <algorithm>
#include <cstdint>
#include <queue>
#include <stdexcept>

namespace planner {

namespace {

using Id = PrerequisiteGraph::Id;

// Marks 'course' and every prerequisite under it as done, with an explicit stack.
void markDoneWithPrerequisites(const PrerequisiteGraph& graph, Id course, std::vector<char>& done) {
    std::vector<Id> stack{course};
    while (!stack.empty()) {
        const Id next = stack.back();
        stack.pop_back();
        if (done[next]) {
            continue;
        }
        done[next] = 1;
        for (const Id need : graph.prerequisitesOf(next)) {
            stack.push_back(need);
        }
    }
}

// Number of 1 bits in a set of courses. Each pass clears the lowest 1 bit, so the loop
// runs once per course in the set (Kernighan's method).
int countBits(std::uint32_t bits) {
    int count = 0;
    for (; bits != 0; bits &= bits - 1) {
        ++count;
    }
    return count;
}

}  // namespace

// Greedy semester planner: Kahn's topological sort with a priority queue, O(V log V + E).
// Each term takes up to 'maxPerTerm' ready courses, tallest chain first, in the family of
// Hu's level schedule. Finding the fewest terms exactly is NP-complete (Ullman, 1975), so
// the plan also carries a lower bound that tells the advisor when it is provably shortest.
SemesterPlan planSemesters(const PrerequisiteGraph& graph, std::size_t maxPerTerm,
                           const std::vector<Id>& completed, TieBreak tieBreak) {
    if (maxPerTerm == 0) {
        throw std::invalid_argument("a term must allow at least one course");
    }
    const std::size_t count = graph.courseCount();
    SemesterPlan plan;

    // Completed courses imply their prerequisites were completed too.
    std::vector<char> done(count, 0);
    for (const Id course : completed) {
        markDoneWithPrerequisites(graph, course, done);
    }
    for (Id id = 0; id < count; ++id) {
        if (done[id]) {
            plan.alreadyDone.push_back(id);
        }
    }

    // How many prerequisites each remaining course is still waiting for (Kahn's in-degree).
    std::vector<std::size_t> waitingFor(count, 0);
    for (Id id = 0; id < count; ++id) {
        if (done[id]) {
            continue;
        }
        ++plan.remaining;
        for (const Id need : graph.prerequisitesOf(id)) {
            if (!done[need]) {
                ++waitingFor[id];
            }
        }
    }

    // Priority: the course with the longest chain still waiting on it goes first, because it
    // decides how many terms are left. A remaining course is never needed by a done course
    // (done sets are closed under prerequisites), so heights over the whole graph equal
    // heights over the remaining courses. Between equal heights, the course that more courses
    // are waiting on goes first, since finishing it opens up the most choices next term.
    const std::vector<std::size_t> height = graph.chainHeights();
    const bool byUnlocks = tieBreak == TieBreak::MostUnlocks;
    auto lowerPriority = [&height, &graph, byUnlocks](Id a, Id b) {
        if (height[a] != height[b]) {
            return height[a] < height[b];
        }
        if (byUnlocks && graph.unlocksOf(a).size() != graph.unlocksOf(b).size()) {
            return graph.unlocksOf(a).size() < graph.unlocksOf(b).size();
        }
        return a > b;  // lower course number first
    };
    std::priority_queue<Id, std::vector<Id>, decltype(lowerPriority)> ready(lowerPriority);
    for (Id id = 0; id < count; ++id) {
        if (!done[id]) {
            plan.longestChain = std::max(plan.longestChain, height[id]);
            if (waitingFor[id] == 0) {
                ready.push(id);
            }
        }
    }

    std::size_t planned = 0;
    while (!ready.empty()) {
        std::vector<Id> term;
        while (!ready.empty() && term.size() < maxPerTerm) {
            term.push_back(ready.top());
            ready.pop();
        }
        // Courses unlocked by this term become available next term, not this one.
        std::vector<Id> unlockedNextTerm;
        for (const Id course : term) {
            for (const Id later : graph.unlocksOf(course)) {
                if (--waitingFor[later] == 0) {
                    unlockedNextTerm.push_back(later);
                }
            }
        }
        for (const Id course : unlockedNextTerm) {
            ready.push(course);
        }
        planned += term.size();
        plan.terms.push_back(std::move(term));
    }
    if (planned != plan.remaining) {
        throw std::logic_error("planSemesters() needs a graph with no loop");
    }

    const std::size_t byCount = (plan.remaining + maxPerTerm - 1) / maxPerTerm;  // rounded up
    plan.lowerBound = std::max(byCount, plan.longestChain);
    return plan;
}

// The true fewest number of terms, found by breadth-first search over every set of
// finished courses. It is O(2^V), so it is limited to 16 courses and used only by the
// tests and the plan_quality benchmark to measure how often the greedy plan is optimal.
std::size_t exactShortestPlanLength(const PrerequisiteGraph& graph, std::size_t maxPerTerm) {
    const std::size_t count = graph.courseCount();
    if (count > 16) {
        throw std::invalid_argument("the exact search is limited to 16 courses");
    }
    if (maxPerTerm == 0) {
        throw std::invalid_argument("a term must allow at least one course");
    }
    // Each set of completed courses is a bit mask; needs[v] holds v's prerequisites.
    std::vector<std::uint32_t> needs(count, 0);
    for (Id id = 0; id < count; ++id) {
        for (const Id need : graph.prerequisitesOf(id)) {
            needs[id] |= std::uint32_t{1} << need;
        }
    }
    const std::uint32_t all = (std::uint32_t{1} << count) - 1;
    std::vector<int> terms(std::size_t{1} << count, -1);  // fewest terms to reach each set
    std::queue<std::uint32_t> frontier;
    terms[0] = 0;
    frontier.push(0);
    while (!frontier.empty()) {
        const std::uint32_t taken = frontier.front();
        frontier.pop();
        if (taken == all) {
            return static_cast<std::size_t>(
                terms[taken]);  // breadth-first: first arrival is fewest
        }
        std::uint32_t available = 0;
        for (Id id = 0; id < count; ++id) {
            const std::uint32_t bit = std::uint32_t{1} << id;
            if ((taken & bit) == 0 && (needs[id] & taken) == needs[id]) {
                available |= bit;
            }
        }
        const int seats = static_cast<int>(std::min<std::size_t>(maxPerTerm, count));
        const int choices = countBits(available);
        auto visit = [&](std::uint32_t next) {
            if (terms[next] < 0) {
                terms[next] = terms[taken] + 1;
                frontier.push(next);
            }
        };
        if (choices <= seats) {
            visit(taken | available);  // everything available fits: take it all
            continue;
        }
        // Otherwise try every way to fill all the seats from the available courses.
        for (std::uint32_t pick = available; pick != 0; pick = (pick - 1) & available) {
            if (countBits(pick) == seats) {
                visit(taken | pick);
            }
        }
    }
    throw std::logic_error("exactShortestPlanLength() needs a graph with no loop");
}

}  // namespace planner
