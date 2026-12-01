// ============================================================================
// test_semester_plan.cpp
// Programmer: Michael Soto
// Date: December 1, 2026
// Version: 2.4.3
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
//
// Intent:
//   Prove the semester planner correct: the ABCU plans worked out by hand, completed
//   courses, the per-term limit, the lower bound, and every rule of a valid plan on hundreds
//   of random catalogs, checked against the exact search.
//
// Decision:
//   The random catalogs are built so a course can only require courses with smaller
//   numbers, which makes every one loop-free by construction, and they use a fixed seed so
//   any failure repeats. The tests check the inequalities that must always hold
//   (exact <= greedy, lower bound <= exact) instead of asserting the greedy plan is always
//   optimal, because it is not, and one test pins down a catalog where it is not.
// ============================================================================
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "doctest.h"
#include "planner/catalog.hpp"
#include "planner/semester_plan.hpp"

using planner::Course;
using planner::CourseTree;
using planner::PrerequisiteGraph;
using planner::SemesterPlan;
using Id = PrerequisiteGraph::Id;

namespace {

// The real ABCU catalog, loaded once and shared by every test in this file.
const planner::Catalog& abcu() {
    static const planner::LoadResult result =
        planner::loadCatalogFile(std::string(PLANNER_SOURCE_DIR) + "/data/abcu_catalog.csv");
    REQUIRE(result.ok());
    return *result.catalog;
}

// A plan's terms as course numbers, so expected plans can be written out by hand.
std::vector<std::vector<std::string>> termNumbers(const PrerequisiteGraph& graph,
                                                  const SemesterPlan& plan) {
    std::vector<std::vector<std::string>> result;
    for (const auto& term : plan.terms) {
        std::vector<std::string> names;
        for (const Id id : term) {
            names.push_back(graph.numberOf(id));
        }
        result.push_back(names);
    }
    return result;
}

// Course number for random course i (RA000, RA001, ...), sorted in creation order.
std::string randomNumber(std::size_t i) {
    return "RA" + std::string(i < 10 ? "00" : "0") + std::to_string(i);
}

// A loop-free catalog of 'count' courses: course i may require any course j < i.
PrerequisiteGraph randomGraph(std::mt19937& random, std::size_t count, double linkChance) {
    std::bernoulli_distribution link(linkChance);
    CourseTree tree;
    for (std::size_t i = 0; i < count; ++i) {
        Course course;
        course.number = randomNumber(i);
        course.title = course.number;
        for (std::size_t j = 0; j < i; ++j) {
            if (link(random)) {
                course.prerequisites.push_back(randomNumber(j));
            }
        }
        tree.insert(std::move(course));
    }
    return PrerequisiteGraph(tree);
}

// Checks every rule of a valid plan; returns false at the first broken rule.
bool isValidPlan(const PrerequisiteGraph& graph, const SemesterPlan& plan, std::size_t limit) {
    std::vector<int> termOf(graph.courseCount(), -1);  // -1: not scheduled
    for (const Id done : plan.alreadyDone) {
        termOf[done] = 0;  // counts as finished before term 1
    }
    for (std::size_t t = 0; t < plan.terms.size(); ++t) {
        if (plan.terms[t].empty() || plan.terms[t].size() > limit) return false;
        for (const Id id : plan.terms[t]) {
            if (termOf[id] != -1) return false;  // scheduled twice
            termOf[id] = static_cast<int>(t) + 1;
        }
    }
    for (Id id = 0; id < graph.courseCount(); ++id) {
        if (termOf[id] == -1) return false;  // never scheduled
        for (const Id need : graph.prerequisitesOf(id)) {
            if (termOf[need] >= termOf[id] && termOf[id] != 0) return false;
        }
    }
    return true;
}

}  // namespace

// Worked by hand first: the longest chain is 6 courses, so 6 terms is provably the minimum.
TEST_CASE("the ABCU plan at 3 per term takes 6 terms, the shortest possible (finding A2)") {
    const PrerequisiteGraph& graph = abcu().graph();
    const SemesterPlan plan = planner::planSemesters(graph, 3);
    using Terms = std::vector<std::vector<std::string>>;
    CHECK(termNumbers(graph, plan) == Terms{{"CSCI100", "MATH201"},
                                            {"CSCI101"},
                                            {"CSCI200", "CSCI301"},
                                            {"CSCI300"},
                                            {"CSCI350"},
                                            {"CSCI400"}});
    CHECK(plan.remaining == 8);
    CHECK(plan.longestChain == 6);
    CHECK(plan.lowerBound == 6);
    CHECK(plan.provablyShortest());
    CHECK(isValidPlan(graph, plan, 3));
}

// Here the course count, not the chain, sets the bound: 8 courses at 1 per term.
TEST_CASE("one course per term takes all 8 terms") {
    const SemesterPlan plan = planner::planSemesters(abcu().graph(), 1);
    CHECK(plan.terms.size() == 8);
    CHECK(plan.lowerBound == 8);
    CHECK(plan.provablyShortest());
}

// Only the 5 courses left are planned, and the bound drops to match.
TEST_CASE("completed courses count their prerequisites as done") {
    const PrerequisiteGraph& graph = abcu().graph();
    const SemesterPlan plan = planner::planSemesters(graph, 3, {*graph.idOf("CSCI200")});
    std::vector<std::string> done;
    for (const Id id : plan.alreadyDone) {
        done.push_back(graph.numberOf(id));
    }
    CHECK(done == std::vector<std::string>{"CSCI100", "CSCI101", "CSCI200"});
    using Terms = std::vector<std::vector<std::string>>;
    CHECK(termNumbers(graph, plan) ==
          Terms{{"MATH201", "CSCI301"}, {"CSCI300"}, {"CSCI350"}, {"CSCI400"}});
    CHECK(plan.remaining == 5);
    CHECK(plan.lowerBound == 4);
    CHECK(plan.provablyShortest());
    CHECK(isValidPlan(graph, plan, 3));
}

// Edge case: an empty plan with a bound of 0, not a crash or an empty term.
TEST_CASE("a student who finished everything has nothing left to plan") {
    const PrerequisiteGraph& graph = abcu().graph();
    const SemesterPlan plan =
        planner::planSemesters(graph, 3, {*graph.idOf("CSCI400"), *graph.idOf("CSCI350")});
    CHECK(plan.alreadyDone.size() == 8);
    CHECK(plan.remaining == 0);
    CHECK(plan.terms.empty());
    CHECK(plan.lowerBound == 0);
}

// A limit of 0 would never finish, and a looped graph has no valid plan, so both throw.
TEST_CASE("bad input to the planner is refused") {
    CHECK_THROWS_AS(planner::planSemesters(abcu().graph(), 0), std::invalid_argument);
    CourseTree loop;
    Course a;
    a.number = "AA100";
    a.prerequisites = {"AA200"};
    Course b;
    b.number = "AA200";
    b.prerequisites = {"AA100"};
    loop.insert(a);
    loop.insert(b);
    CHECK_THROWS_AS(planner::planSemesters(PrerequisiteGraph(loop), 2), std::logic_error);
}

// The exact search is the yardstick for the greedy planner, so it is checked first; it
// refuses 17 courses because its cost doubles with every course.
TEST_CASE("the exact search agrees with the hand-worked ABCU answers") {
    const PrerequisiteGraph& graph = abcu().graph();
    CHECK(planner::exactShortestPlanLength(graph, 3) == 6);
    CHECK(planner::exactShortestPlanLength(graph, 1) == 8);
    std::mt19937 random(1);
    CHECK_THROWS_AS(planner::exactShortestPlanLength(randomGraph(random, 17, 0.1), 3),
                    std::invalid_argument);
}

// Checks the inequalities that must always hold instead of claiming the greedy plan is
// always optimal, which it is not. Fixed seed, so any failure repeats.
TEST_CASE("on 600 random catalogs every plan is valid and exact <= greedy, bound <= exact") {
    std::mt19937 random(499);
    int matched = 0;
    for (int trial = 0; trial < 600; ++trial) {
        const std::size_t count = 6 + static_cast<std::size_t>(trial % 7);  // 6 to 12 courses
        const std::size_t limit = 2 + static_cast<std::size_t>(trial % 3);  // 2 to 4 per term
        const PrerequisiteGraph graph = randomGraph(random, count, 0.25);
        const SemesterPlan plan = planner::planSemesters(graph, limit);
        REQUIRE(isValidPlan(graph, plan, limit));
        const std::size_t best = planner::exactShortestPlanLength(graph, limit);
        REQUIRE(plan.lowerBound <= best);
        REQUIRE(best <= plan.terms.size());
        if (plan.provablyShortest()) {
            REQUIRE(best == plan.terms.size());  // the bound's promise holds
        }
        matched += best == plan.terms.size() ? 1 : 0;
    }
    CHECK(matched > 0);
}

namespace {

// Builds a graph straight from (number, prerequisites) pairs, skipping the file loader, so
// a test can write a small hand-made catalog inline. Each title is its course number.
PrerequisiteGraph graphOf(
    const std::vector<std::pair<std::string, std::vector<std::string>>>& rows) {
    CourseTree tree;
    for (const auto& row : rows) {
        Course course;
        course.number = row.first;
        course.title = row.first;
        course.prerequisites = row.second;
        tree.insert(std::move(course));
    }
    return PrerequisiteGraph(tree);
}

}  // namespace

// The case that led to the MostUnlocks tie-break rule (165 losses down to 48 of 216,000).
TEST_CASE("breaking ties by unlocks wins a term that breaking ties by number loses") {
    // Found by a random search over small catalogs. RA000, RA001 and RA002 all have chains of
    // two, but RA002 unlocks three courses. Taking it first fits everything in three terms.
    const PrerequisiteGraph graph = graphOf({{"RA000", {}},
                                             {"RA001", {}},
                                             {"RA002", {}},
                                             {"RA003", {"RA000", "RA002"}},
                                             {"RA004", {"RA000", "RA002"}},
                                             {"RA005", {"RA001", "RA002"}}});
    const SemesterPlan byNumber = planner::planSemesters(graph, 2, {}, planner::TieBreak::ByNumber);
    const SemesterPlan byUnlocks = planner::planSemesters(graph, 2);
    CHECK(planner::exactShortestPlanLength(graph, 2) == 3);
    CHECK(byNumber.terms.size() == 4);
    CHECK_FALSE(byNumber.provablyShortest());
    CHECK(byUnlocks.terms.size() == 3);
    CHECK(byUnlocks.provablyShortest());
}

// Honest reporting: when the plan may not be shortest, the planner does not claim it is.
TEST_CASE("an 8-course catalog where the greedy plan still loses a term, and says so") {
    // The smallest such catalog the random search found for the default rule: the plan takes
    // 5 terms, the best plan 4, and the lower bound of 4 means the plan cannot claim to be
    // the shortest. The advisor is told it is at most one term longer than the best.
    const PrerequisiteGraph graph = graphOf({{"RA000", {}},
                                             {"RA001", {}},
                                             {"RA002", {}},
                                             {"RA003", {"RA001", "RA002"}},
                                             {"RA004", {"RA000", "RA001"}},
                                             {"RA005", {"RA001", "RA002", "RA003", "RA004"}},
                                             {"RA006", {"RA001", "RA003", "RA004"}},
                                             {"RA007", {"RA002", "RA004"}}});
    const SemesterPlan plan = planner::planSemesters(graph, 2);
    CHECK(isValidPlan(graph, plan, 2));
    CHECK(plan.terms.size() == 5);
    CHECK(planner::exactShortestPlanLength(graph, 2) == 4);
    CHECK(plan.lowerBound == 4);
    CHECK_FALSE(plan.provablyShortest());
}
