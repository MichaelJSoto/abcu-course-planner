// ============================================================================
// test_graph.cpp
// Programmer: Michael Soto
// Date: November 22, 2026
// Version: 2.4.2
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
//
// Intent:
//   Prove the prerequisite graph correct on the real ABCU catalog and on the shapes that
//   break naive code: a loop (the code review's CSCI200 and CSCI300), a loop behind a long
//   tail, a ladder of shared prerequisites, and a 100,000-course chain.
//
// Decision:
//   The ABCU answers are worked out by hand from the catalog file and written into the
//   tests, so the graph is checked against an independent answer rather than against itself.
//   The ladder test counts how many expansions naive recursion would make, which turns the
//   value of memoization into a number instead of a claim.
// ============================================================================
#include <algorithm>
#include <stdexcept>
#include <string>
#include <vector>

#include "doctest.h"
#include "planner/catalog.hpp"
#include "planner/graph.hpp"

using planner::Course;
using planner::CourseTree;
using planner::LoadResult;
using planner::PrerequisiteGraph;
using Id = PrerequisiteGraph::Id;

namespace {

const std::string kSourceDir = PLANNER_SOURCE_DIR;

// Course numbers for a list of vertices, for readable comparisons.
std::vector<std::string> numbers(const PrerequisiteGraph& graph, const std::vector<Id>& ids) {
    std::vector<std::string> result;
    for (const Id id : ids) {
        result.push_back(graph.numberOf(id));
    }
    return result;
}

// Adds a course whose title is its number; graph tests only care about the links.
void add(CourseTree& tree, const std::string& number, std::vector<std::string> prerequisites) {
    Course course;
    course.number = number;
    course.title = number;
    course.prerequisites = std::move(prerequisites);
    tree.insert(std::move(course));
}

// "C000042" style numbers, so string order matches numeric order.
std::string chainNumber(int i) {
    std::string digits = std::to_string(i);
    return "C" + std::string(6 - digits.size(), '0') + digits;
}

// How many prerequisite expansions plain recursion makes with no memo: every path counts.
long long naiveExpansions(const PrerequisiteGraph& graph, Id course) {
    long long total = 0;
    for (const Id need : graph.prerequisitesOf(course)) {
        total += 1 + naiveExpansions(graph, need);
    }
    return total;
}

// The real ABCU catalog, loaded once and shared by every test in this file.
const planner::Catalog& abcu() {
    static const LoadResult result =
        planner::loadCatalogFile(kSourceDir + "/data/abcu_catalog.csv");
    REQUIRE(result.ok());
    return *result.catalog;
}

}  // namespace

// Both directions of every link must be built: what a course requires and what it unlocks.
TEST_CASE("the ABCU graph has 8 courses, 8 links and both adjacency lists") {
    const PrerequisiteGraph& graph = abcu().graph();
    CHECK(graph.courseCount() == 8);
    CHECK(graph.edgeCount() == 8);
    CHECK(graph.numberOf(0) == "CSCI100");  // vertices are in course-number order
    CHECK(graph.numberOf(7) == "MATH201");
    const Id csci300 = *graph.idOf("CSCI300");
    CHECK(numbers(graph, graph.prerequisitesOf(csci300)) ==
          std::vector<std::string>{"CSCI200", "MATH201"});
    const Id csci101 = *graph.idOf("CSCI101");
    CHECK(numbers(graph, graph.unlocksOf(csci101)) ==
          std::vector<std::string>{"CSCI200", "CSCI301"});
    CHECK_FALSE(graph.idOf("CSCI999"));
}

// The real catalog must pass the loop check, or the planner would refuse it.
TEST_CASE("the ABCU catalog has no prerequisite loop") {
    CHECK_FALSE(abcu().graph().findCycle());
}

// Expected values were worked out on paper from the ABCU file before the code ran.
TEST_CASE("chain depths match the catalog worked by hand") {
    const PrerequisiteGraph& graph = abcu().graph();
    const std::vector<std::size_t>& depth = abcu().depths();
    CHECK(depth[*graph.idOf("CSCI100")] == 1);
    CHECK(depth[*graph.idOf("MATH201")] == 1);
    CHECK(depth[*graph.idOf("CSCI101")] == 2);
    CHECK(depth[*graph.idOf("CSCI200")] == 3);
    CHECK(depth[*graph.idOf("CSCI301")] == 3);
    CHECK(depth[*graph.idOf("CSCI300")] == 4);
    CHECK(depth[*graph.idOf("CSCI350")] == 5);
    CHECK(depth[*graph.idOf("CSCI400")] == 6);
}

// CS 300 showed only CSCI400's two direct prerequisites; option 4 shows all seven.
TEST_CASE("CSCI400 needs seven courses first, in an order that can be followed (finding A1)") {
    const PrerequisiteGraph& graph = abcu().graph();
    const Id csci400 = *graph.idOf("CSCI400");
    const std::vector<Id> before = graph.allPrerequisites(csci400, abcu().depths());
    CHECK(numbers(graph, before) == std::vector<std::string>{"CSCI100", "MATH201", "CSCI101",
                                                             "CSCI200", "CSCI301", "CSCI300",
                                                             "CSCI350"});
    // Every course appears after all of its own prerequisites.
    for (std::size_t i = 0; i < before.size(); ++i) {
        for (const Id need : graph.prerequisitesOf(before[i])) {
            const auto at = std::find(before.begin(), before.end(), need);
            REQUIRE(at != before.end());
            CHECK(static_cast<std::size_t>(at - before.begin()) < i);
        }
    }
    CHECK(graph.allPrerequisites(*graph.idOf("CSCI100"), abcu().depths()).empty());
}

// Six courses in a chain means no plan can finish CSCI400 in fewer than six terms.
TEST_CASE("the longest chain to CSCI400 is six courses") {
    const PrerequisiteGraph& graph = abcu().graph();
    const std::vector<Id> chain = graph.longestChainTo(*graph.idOf("CSCI400"), abcu().depths());
    CHECK(numbers(graph, chain) == std::vector<std::string>{"CSCI100", "CSCI101", "CSCI200",
                                                            "CSCI300", "CSCI350", "CSCI400"});
}

// Replays the code review file that CS 300 loaded "successfully" despite its loop.
TEST_CASE("the code review's loop file is refused with the loop spelled out (finding A6)") {
    const LoadResult result =
        planner::loadCatalogFile(kSourceDir + "/tests/fixtures/code_review/1_cycle.csv");
    CHECK_FALSE(result.ok());
    REQUIRE(result.errors.size() == 1);
    CHECK(result.errors[0].line == 2);
    CHECK(result.errors[0].message ==
          "starts a prerequisite loop: CSCI200 requires CSCI300, which requires CSCI200, so no "
          "student could finish these courses");
}

// Only the courses inside the loop are named, and the depth search refuses a looped graph.
TEST_CASE("a loop behind a tail is reported without the tail") {
    CourseTree tree;
    add(tree, "AA100", {"AA200"});  // tail: leads into the loop but is not part of it
    add(tree, "AA200", {"AA300"});
    add(tree, "AA300", {"AA400"});
    add(tree, "AA400", {"AA200"});
    const PrerequisiteGraph graph(tree);
    const auto loop = graph.findCycle();
    REQUIRE(loop);
    CHECK(numbers(graph, *loop) == std::vector<std::string>{"AA200", "AA300", "AA400", "AA200"});
    CHECK_THROWS_AS(graph.chainDepths(), std::logic_error);
}

// 40 courses are listed once each, where naive recursion would make 2,097,150 expansions.
TEST_CASE("memoization expands each shared prerequisite once") {
    // A ladder of 20 levels, two courses per level, each requiring both courses below it.
    // The number of paths doubles at every level.
    CourseTree tree;
    for (int level = 1; level <= 20; ++level) {
        const std::string suffix = (level < 10 ? "00" : "0") + std::to_string(level);
        std::vector<std::string> below;
        if (level > 1) {
            const std::string prior = (level - 1 < 10 ? "00" : "0") + std::to_string(level - 1);
            below = {"LA" + prior, "LB" + prior};
        }
        add(tree, "LA" + suffix, below);
        add(tree, "LB" + suffix, below);
    }
    add(tree, "TOP999", {"LA020", "LB020"});
    const PrerequisiteGraph graph(tree);
    const std::vector<std::size_t> depths = graph.chainDepths();
    const Id top = *graph.idOf("TOP999");
    CHECK(graph.allPrerequisites(top, depths).size() == 40);  // each course listed once
    CHECK(naiveExpansions(graph, top) == 2097150);            // 2 x (2^20 - 1) without a memo
    CHECK(depths[top] == 21);
}

// The recursion probe overflowed on chains of 15,000 (Debug) and 25,000 (Release) courses;
// the explicit stacks here pass 100,000.
TEST_CASE("a 100,000-course chain is handled without recursion") {
    CourseTree tree;
    const int length = 100000;
    add(tree, chainNumber(0), {});
    for (int i = 1; i < length; ++i) {
        add(tree, chainNumber(i), {chainNumber(i - 1)});
    }
    const PrerequisiteGraph graph(tree);
    CHECK_FALSE(graph.findCycle());
    const std::vector<std::size_t> depths = graph.chainDepths();
    const Id last = *graph.idOf(chainNumber(length - 1));
    CHECK(depths[last] == static_cast<std::size_t>(length));
    CHECK(graph.longestChainTo(last, depths).size() == static_cast<std::size_t>(length));
    CHECK(graph.allPrerequisites(last, depths).size() == static_cast<std::size_t>(length - 1));
}

// The longest possible loop: the search must walk the whole chain to find it.
TEST_CASE("a loop closing the end of a 100,000-course chain is found") {
    CourseTree tree;
    const int length = 100000;
    add(tree, chainNumber(0), {chainNumber(length - 1)});  // the first course needs the last
    for (int i = 1; i < length; ++i) {
        add(tree, chainNumber(i), {chainNumber(i - 1)});
    }
    const auto loop = PrerequisiteGraph(tree).findCycle();
    REQUIRE(loop);
    CHECK(loop->size() == static_cast<std::size_t>(length) + 1);
    CHECK(loop->front() == loop->back());
}
