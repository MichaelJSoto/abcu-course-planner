// ============================================================================
// graph_scaling.cpp
// Programmer: Michael Soto
// Date: November 22, 2026
// Version: 2.4.4
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
//
// Intent:
//   Check the graph algorithms' Big-O claims against measured time: building the graph,
//   cycle detection and chain depths should grow with V + E, and the semester plan with
//   V log V + E, on generated catalogs of 1,000 to 100,000 courses.
//
// Decision:
//   Dividing each time by its claimed cost gives nanoseconds per unit of work. If the claim
//   holds, that figure stays roughly flat as the catalog grows 100 times; a figure that grew
//   steadily would expose a hidden extra factor. Each course requires 0 to 3 courses chosen
//   from the 50 just before it, which gives long prerequisite chains like a real program and
//   can never create a loop.
// ============================================================================
#include <cmath>
#include <cstdio>
#include <random>
#include <string>
#include <vector>

#include "bench_common.hpp"
#include "planner/graph.hpp"
#include "planner/semester_plan.hpp"

namespace {

// Each measurement is the median of this many timed runs, so one slow run cannot skew it.
constexpr int kRuns = 7;

// Course number for generated course i, zero-padded (C000042) so the numbers sort in the
// same order they were made.
std::string number(std::size_t i) {
    std::string digits = std::to_string(i);
    return "C" + std::string(6 - digits.size(), '0') + digits;
}

// Prints one CSV row: the median time in milliseconds and the time per unit of work,
// where the unit is the Big-O term being checked (V + E, or V log V + E). A flat
// per-unit column across sizes is the evidence that the Big-O claim holds.
void report(const char* operation, std::size_t courses, std::size_t links, double nanoseconds,
            double units, const char* unit) {
    std::printf("%s,%zu,%zu,%.3f,%.2f,%s\n", operation, courses, links, nanoseconds / 1.0e6,
                nanoseconds / units, unit);
}

}  // namespace

// Generates catalogs from 1,000 to 100,000 courses, each course requiring up to 3 of the
// 50 courses before it (so there are no loops), and times every graph algorithm on each.
int main() {
    // A '#' header line for readers, then the CSV column names.
    std::printf("# Graph scaling benchmark. %s, %s build, median of %d runs after a warm-up.\n",
                bench::compilerName().c_str(), bench::buildType(), kRuns);
    std::printf("operation,courses,links,median_ms,ns_per_unit,unit\n");

    for (const std::size_t count : {1000, 2000, 5000, 10000, 20000, 50000, 100000}) {
        // Build a catalog of 'count' courses with a fixed seed, so every run times the same one.
        std::mt19937 random(2026);
        planner::CourseTree tree;
        for (std::size_t i = 0; i < count; ++i) {
            planner::Course course;
            course.number = number(i);
            course.title = course.number;
            const std::uint32_t wanted = bench::below(random, 4);  // 0 to 3 prerequisites
            // Prerequisites come only from the 50 courses before this one, so no loop can form.
            const std::size_t window = i < 50 ? i : 50;
            for (std::uint32_t k = 0; k < wanted && window > 0; ++k) {
                const std::string need =
                    number(i - 1 - bench::below(random, static_cast<std::uint32_t>(window)));
                // Skip a prerequisite the random draw already picked for this course.
                if (std::find(course.prerequisites.begin(), course.prerequisites.end(), need) ==
                    course.prerequisites.end()) {
                    course.prerequisites.push_back(need);
                }
            }
            tree.insert(std::move(course));
        }

        // Time building the graph from the tree, then count its courses (V) and links (E).
        planner::PrerequisiteGraph graph;
        const double build = bench::medianNanoseconds(
            kRuns, [] {}, [&] { graph = planner::PrerequisiteGraph(tree); });
        const double v = static_cast<double>(graph.courseCount());
        const double e = static_cast<double>(graph.edgeCount());
        report("build_graph", count, graph.edgeCount(), build, v + e, "V+E");

        // The loop check, the depth of every course, and a full plan, each on the same graph.
        report("find_cycle", count, graph.edgeCount(),
               bench::medianNanoseconds(
                   kRuns, [] {}, [&] { bench::sink += graph.findCycle() ? 1u : 0u; }),
               v + e, "V+E");

        report("chain_depths", count, graph.edgeCount(),
               bench::medianNanoseconds(
                   kRuns, [] {}, [&] { bench::sink += graph.chainDepths().back(); }),
               v + e, "V+E");

        report("semester_plan_5_per_term", count, graph.edgeCount(),
               bench::medianNanoseconds(
                   kRuns, [] {},
                   [&] { bench::sink += planner::planSemesters(graph, 5).terms.size(); }),
               v * std::log2(v) + e, "V*log2(V)+E");  // the planner's heap adds a log factor
    }
    return 0;
}
