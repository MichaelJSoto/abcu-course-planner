// ============================================================================
// plan_quality.cpp
// Programmer: Michael Soto
// Date: November 22, 2026
// Version: 2.4.4
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
//
// Intent:
//   Measure how close the greedy semester planner comes to the true shortest plan, and
//   compare the two tie-break rules, on 216,000 small random catalogs where the exact
//   answer can still be computed.
//
// Decision:
//   The random catalogs come from std::mt19937 compared against a fixed threshold instead of
//   std::bernoulli_distribution, because the standard does not fix how a distribution turns
//   random bits into results, and the counts below should come out the same on MSVC and GCC.
//   A course may only require courses with smaller numbers, so every catalog is loop-free.
//   Output is JSON on standard output, saved to docs/evidence/plan_quality.json.
// ============================================================================
#include <cstdint>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

#include "planner/semester_plan.hpp"

using planner::PrerequisiteGraph;

namespace {

// Running totals for one tie-break rule across every random catalog.
struct Tally {
    long optimal = 0;    // plans with exactly the fewest possible terms
    long lostTerm = 0;   // plans longer than the fewest possible
    long maxGap = 0;     // largest number of extra terms seen
    long certified = 0;  // plans whose lower bound proved them shortest
};

// Course number for random course i (RA000 to RA011).
std::string number(std::size_t i) {
    return "RA" + std::string(i < 10 ? "00" : "0") + std::to_string(i);
}

// A loop-free catalog: course i requires course j < i with probability chance.
PrerequisiteGraph randomGraph(std::mt19937& random, std::size_t count, double chance) {
    const auto threshold = static_cast<std::uint64_t>(chance * 4294967296.0);  // chance * 2^32
    planner::CourseTree tree;
    for (std::size_t i = 0; i < count; ++i) {
        planner::Course course;
        course.number = number(i);
        course.title = course.number;
        for (std::size_t j = 0; j < i; ++j) {
            if (static_cast<std::uint64_t>(random()) < threshold) {
                course.prerequisites.push_back(number(j));
            }
        }
        tree.insert(std::move(course));
    }
    return PrerequisiteGraph(tree);
}

// Adds one greedy plan to the tally, compared with 'best', the exact fewest terms.
void record(Tally& tally, const planner::SemesterPlan& plan, std::size_t best) {
    const long gap = static_cast<long>(plan.terms.size()) - static_cast<long>(best);
    if (gap == 0) {
        ++tally.optimal;
    } else {
        ++tally.lostTerm;
    }
    tally.maxGap = gap > tally.maxGap ? gap : tally.maxGap;
    tally.certified += plan.provablyShortest() ? 1 : 0;
}

// Writes one tally as a JSON object, the format of docs/evidence/plan_quality.json.
void printTally(const char* name, const Tally& tally, bool last) {
    std::printf(
        "    \"%s\": {\"optimal\": %ld, \"lost_a_term\": %ld, \"max_extra_terms\": %ld, "
        "\"proved_shortest_by_bound\": %ld}%s\n",
        name, tally.optimal, tally.lostTerm, tally.maxGap, tally.certified, last ? "" : ",");
}

}  // namespace

// Runs both tie-break rules on 216,000 random catalogs (9 sizes x 4 link chances x 2
// limits x 3,000 trials) and compares each plan with the exact search. The output is
// saved as docs/evidence/plan_quality.json and explained in docs/BENCHMARKS.md.
int main() {
    std::mt19937 random(2026);  // fixed seed: the same catalogs on every run
    // One tally per tie-break rule, filled as the trials run.
    Tally byNumber;
    Tally mostUnlocks;
    long trials = 0;
    // Every combination of catalog size, link chance and per-term limit, 3,000 times each.
    for (std::size_t count = 4; count <= 12; ++count) {
        for (const double chance : {0.15, 0.25, 0.35, 0.5}) {
            for (std::size_t limit = 2; limit <= 3; ++limit) {
                for (int trial = 0; trial < 3000; ++trial) {
                    // A random loop-free catalog, and its true shortest plan from the exact search.
                    const PrerequisiteGraph graph = randomGraph(random, count, chance);
                    const std::size_t best = planner::exactShortestPlanLength(graph, limit);
                    // Plan it with each rule and score that plan against the best.
                    record(byNumber,
                           planner::planSemesters(graph, limit, {}, planner::TieBreak::ByNumber),
                           best);
                    record(mostUnlocks,
                           planner::planSemesters(graph, limit, {}, planner::TieBreak::MostUnlocks),
                           best);
                    ++trials;
                }
            }
        }
    }
    // Print the results as JSON, the format docs/evidence/plan_quality.json is saved in.
    std::printf("{\n");
    std::printf(
        "  \"description\": \"Greedy semester plans compared with the exact shortest "
        "plan on random loop-free catalogs of 4 to 12 courses, link chances 0.15 to "
        "0.5, 2 or 3 courses per term, seed 2026\",\n");
    std::printf("  \"trials\": %ld,\n", trials);
    std::printf("  \"tie_break\": {\n");
    printTally("by_number", byNumber, false);
    printTally("most_unlocks", mostUnlocks, true);
    std::printf("  }\n}\n");
    return 0;
}
