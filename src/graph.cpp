// ============================================================================
// graph.cpp
// Programmer: Michael Soto
// Date: November 22, 2026
// Version: 2.4.2
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
//
// Intent:
//   Implement the prerequisite graph: building the adjacency lists, cycle detection, the
//   memoized chain depths and heights, full prerequisite lists, and the longest chain to
//   a course.
//
// Decision:
//   Each search keeps its own stack of (course, next prerequisite to look at) pairs. That
//   stack is exactly the current search path, so when a loop is found, the loop is read
//   straight off the stack with no extra parent table. Courses are visited in course-number
//   order and prerequisites in file order, so the same catalog always reports the same loop.
// ============================================================================
#include "planner/graph.hpp"

#include <algorithm>
#include <cstdint>
#include <stdexcept>
#include <utility>

namespace planner {

namespace {

// The three colors of a depth-first search: White is not reached yet, Gray is on the current
// path, and Black is finished. Reaching a Gray course again means the path has looped.
enum class Color : std::uint8_t { White, Gray, Black };

// One step of an iterative depth-first search: a course and how far through its
// prerequisite list the search has gone.
struct Frame {
    PrerequisiteGraph::Id course;
    std::size_t next;
};

// Memoized depth-first search for the longest chain that starts at each vertex and follows
// 'edges', counting the vertex itself. Each vertex's answer is computed once, so the whole
// table costs O(V + E). Following prerequisite edges gives chain depths; following
// unlock edges gives chain heights.
std::vector<std::size_t> longestChains(
    const std::vector<std::vector<PrerequisiteGraph::Id>>& edges) {
    using Id = PrerequisiteGraph::Id;
    // depth[v] = 1 + the largest value among the courses v points to. 0 marks "not
    // computed yet"; once set, a value is reused by every later course instead of being
    // searched again.
    std::vector<std::size_t> depth(edges.size(), 0);
    std::vector<char> onStack(edges.size(), 0);  // guards the no-loop precondition
    std::vector<Frame> stack;
    for (Id start = 0; start < edges.size(); ++start) {
        if (depth[start] != 0) {
            continue;  // memoized
        }
        stack.push_back({start, 0});
        onStack[start] = 1;
        while (!stack.empty()) {
            Frame& top = stack.back();
            const std::vector<Id>& needs = edges[top.course];
            // Skip neighbors whose value is already known.
            while (top.next < needs.size() && depth[needs[top.next]] != 0) {
                ++top.next;
            }
            if (top.next < needs.size()) {
                const Id need = needs[top.next];
                if (onStack[need]) {
                    // A loop would make this search run forever; the loader rejects loops
                    // first, so reaching this line means a caller skipped that check.
                    throw std::logic_error("chain lengths need a graph with no loop");
                }
                onStack[need] = 1;
                stack.push_back({need, 0});  // compute this neighbor first
                continue;
            }
            // Every neighbor is known: the chain from here is one longer than the longest of them.
            std::size_t deepest = 0;
            for (const Id need : needs) {
                deepest = std::max(deepest, depth[need]);
            }
            depth[top.course] = deepest + 1;
            onStack[top.course] = 0;
            stack.pop_back();
        }
    }
    return depth;
}

}  // namespace

// Builds both adjacency lists from the tree in O(V + E): 'requires_' points from a course to
// its prerequisites, and 'unlocks_' points the other way, so a search can run in either
// direction without rebuilding anything.
PrerequisiteGraph::PrerequisiteGraph(const CourseTree& courses) {
    // Vertices in course-number order: the in-order walk is already sorted, O(V).
    numbers_.reserve(courses.size());
    courses.forEachInOrder([this](const Course& course) { numbers_.push_back(course.number); });
    ids_.reserve(numbers_.size());
    for (Id id = 0; id < numbers_.size(); ++id) {
        ids_.emplace(numbers_[id], id);
    }

    // Edges: one pass over every course's prerequisite list, O(E) expected.
    requires_.resize(numbers_.size());
    unlocks_.resize(numbers_.size());
    Id id = 0;
    courses.forEachInOrder([&](const Course& course) {
        for (const std::string& prerequisite : course.prerequisites) {
            const auto found = ids_.find(prerequisite);
            if (found == ids_.end()) {
                continue;  // unknown course: the loader reports these before building a graph
            }
            requires_[id].push_back(found->second);
            unlocks_[found->second].push_back(id);  // filled in id order, so already sorted
            ++edges_;
        }
        ++id;
    });
}

// Turns a course number into its vertex id with one hash lookup, O(1) expected.
std::optional<PrerequisiteGraph::Id> PrerequisiteGraph::idOf(std::string_view number) const {
    const auto found = ids_.find(std::string(number));
    if (found == ids_.end()) {
        return std::nullopt;
    }
    return found->second;
}

// Three-color depth-first search over every course, O(V + E). Finding A6: CS 300 loaded a
// catalog where two courses required each other. This returns the loop course by course,
// so the error message can name it instead of only saying a loop exists.
std::optional<std::vector<PrerequisiteGraph::Id>> PrerequisiteGraph::findCycle() const {
    std::vector<Color> color(numbers_.size(), Color::White);
    std::vector<Frame> path;  // the gray courses, in the order the search reached them
    for (Id start = 0; start < numbers_.size(); ++start) {
        if (color[start] != Color::White) {
            continue;
        }
        color[start] = Color::Gray;
        path.push_back({start, 0});
        while (!path.empty()) {
            Frame& top = path.back();
            if (top.next == requires_[top.course].size()) {
                color[top.course] = Color::Black;  // every prerequisite explored: finished
                path.pop_back();
                continue;
            }
            const Id prerequisite = requires_[top.course][top.next++];
            if (color[prerequisite] == Color::Gray) {
                // Back edge: the path has returned to a course it is still inside. The loop is
                // the part of the path from that course to here, then that course again.
                const auto from = std::find_if(path.begin(), path.end(), [&](const Frame& f) {
                    return f.course == prerequisite;
                });
                std::vector<Id> cycle;
                for (auto it = from; it != path.end(); ++it) {
                    cycle.push_back(it->course);
                }
                cycle.push_back(prerequisite);
                return cycle;
            }
            if (color[prerequisite] == Color::White) {
                color[prerequisite] = Color::Gray;
                path.push_back({prerequisite, 0});  // 'top' is not used after this push
            }
            // Black: already finished and known to be loop-free, so nothing to do.
        }
    }
    return std::nullopt;
}

// Longest prerequisite chain ending at each course (how many terms it takes to reach it).
std::vector<std::size_t> PrerequisiteGraph::chainDepths() const {
    return longestChains(requires_);
}

// Longest chain of later courses waiting on each course; the semester planner schedules
// the tallest first, because those courses decide how many terms are left.
std::vector<std::size_t> PrerequisiteGraph::chainHeights() const {
    return longestChains(unlocks_);
}

// Every course that must come before 'course', each listed once (finding A1: CS 300 showed
// only direct prerequisites). The 'seen' memo keeps this at O(V + E) plus the sort, where a
// naive recursion would expand a shared prerequisite once for every path that reaches it.
std::vector<PrerequisiteGraph::Id> PrerequisiteGraph::allPrerequisites(
    Id course, const std::vector<std::size_t>& depths) const {
    std::vector<char> seen(numbers_.size(), 0);  // the memo: a course is expanded only once
    std::vector<Id> found;
    std::vector<Id> stack(requires_.at(course).begin(), requires_.at(course).end());
    while (!stack.empty()) {
        const Id next = stack.back();
        stack.pop_back();
        if (seen[next]) {
            continue;  // already listed through another path
        }
        seen[next] = 1;
        found.push_back(next);
        for (const Id need : requires_[next]) {
            if (!seen[need]) {
                stack.push_back(need);
            }
        }
    }
    // Shallower courses first: a prerequisite always has a smaller depth than the course
    // that needs it, so this order can be followed term by term.
    std::sort(found.begin(), found.end(),
              [&](Id a, Id b) { return depths[a] != depths[b] ? depths[a] < depths[b] : a < b; });
    return found;
}

// The longest chain of prerequisites that ends at 'course', first course first. It walks
// back one depth level at a time, so it costs O(chain length times prerequisites per course).
std::vector<PrerequisiteGraph::Id> PrerequisiteGraph::longestChainTo(
    Id course, const std::vector<std::size_t>& depths) const {
    std::vector<Id> chain{course};
    Id current = course;
    while (depths[current] > 1) {
        // Step back to a prerequisite exactly one level shallower; one always exists, because
        // that is how the depth was defined. Prerequisites are scanned in id order for ties.
        Id best = numbers_.size();
        for (const Id need : requires_[current]) {
            if (depths[need] + 1 == depths[current] && need < best) {
                best = need;
            }
        }
        chain.push_back(best);
        current = best;
    }
    std::reverse(chain.begin(), chain.end());
    return chain;
}

}  // namespace planner
