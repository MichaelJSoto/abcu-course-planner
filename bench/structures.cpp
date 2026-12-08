// ============================================================================
// structures.cpp
// Programmer: Michael Soto
// Date: November 22, 2026
// Version: 2.4.4
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
//
// Intent:
//   Measure the data structure choice instead of assuming it: time my AVL tree against
//   std::map, std::unordered_map and a sorted std::vector on catalogs of 1,000 to 100,000
//   courses, for the three things the planner does with a catalog (load it, look courses up,
//   list it in order) and the one thing an editable catalog would add (insert one course).
//
// Decision:
//   Every structure stores the same Course records and receives them in the same random
//   order. Loading builds the structure from scratch (the sorted vector appends everything
//   and sorts once, which is how a real loader would fill it). Lookups search for every
//   course once, in a different random order. Listing visits every course in course-number
//   order and adds up the title lengths, so the work cannot be optimized away; the hash map
//   has no order, so listing it includes copying pointers and sorting them, which is the
//   real cost of choosing it. Inserting one course is timed as 1,000 single insertions into
//   an already loaded catalog, the case where a sorted vector must shift everything after the
//   new course. Results are CSV on standard output, one row per measurement.
// ============================================================================
#include <algorithm>
#include <cstdio>
#include <map>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>

#include "bench_common.hpp"
#include "planner/course_tree.hpp"

using planner::Course;

namespace {

// Each measurement is the median of this many timed runs, so one slow run cannot skew it.
constexpr int kRuns = 7;
constexpr std::size_t kExtra = 1000;  // courses inserted one at a time into a loaded catalog

// One CSV row. 'operations' is how many loads, lookups, visits or inserts the time covers.
void report(const char* structure, const char* operation, std::size_t courses, double nanoseconds,
            std::size_t operations) {
    std::printf("%s,%s,%zu,%.3f,%.1f\n", structure, operation, courses, nanoseconds / 1.0e6,
                nanoseconds / static_cast<double>(operations));
}

// Sort order for the sorted-vector catalog: by course number, the same order the tree keeps.
bool byNumber(const Course& a, const Course& b) {
    return a.number < b.number;
}

}  // namespace

// Times load, lookup, sorted listing and single inserts for four structures (the AVL tree,
// std::map, std::unordered_map and a sorted std::vector) at 1,000 to 100,000 courses.
// This is the measurement Project One never made: it tests the tree choice with numbers.
int main() {
    // Header lines start with '#', so the plotting script can skip them; then the CSV header.
    std::printf("# Data structure benchmark. %s, %s build, median of %d runs after a warm-up.\n",
                bench::compilerName().c_str(), bench::buildType(), kRuns);
    std::printf(
        "# insert_one: %zu single insertions into a catalog that already holds 'courses'.\n",
        kExtra);
    std::printf("structure,operation,courses,median_ms,ns_per_operation\n");

    // Every structure is measured at each catalog size, from 1,000 to 100,000 courses.
    for (const std::size_t count : {1000, 2000, 5000, 10000, 20000, 50000, 100000}) {
        // Make the courses, set the last kExtra aside for insert_one, and shuffle the lookup
        // keys with a fixed seed so every structure searches in the same order.
        std::vector<Course> source = bench::makeCourses(count + kExtra, 300);
        const std::vector<Course> extra(source.end() - kExtra, source.end());  // not in the catalog
        source.resize(count);
        std::vector<std::string> lookups;
        for (const Course& course : source)
            lookups.push_back(course.number);
        std::shuffle(lookups.begin(), lookups.end(), std::mt19937(499));

        // Each timed load gets a fresh copy of the courses and an empty structure, both made
        // outside the timer, so freeing the previous run's structure is not counted as loading.
        std::vector<Course> input;

        // ---- AVL tree (CourseTree) ----
        planner::CourseTree tree;
        // Load: insert every course into an empty tree; each insert rebalances as it goes.
        report("avl_tree", "load", count,
               bench::medianNanoseconds(
                   kRuns,
                   [&] {
                       input = source;
                       tree = planner::CourseTree();
                   },
                   [&] {
                       for (Course& course : input)
                           tree.insert(std::move(course));
                   }),
               count);
        // Lookup: find every course once, in shuffled order, O(log n) each.
        report("avl_tree", "lookup", count,
               bench::medianNanoseconds(
                   kRuns, [] {},
                   [&] {
                       for (const std::string& key : lookups)
                           bench::sink += tree.find(key)->line;
                   }),
               count);
        // Sorted list: the in-order walk visits courses in number order with no sort.
        report("avl_tree", "sorted_list", count,
               bench::medianNanoseconds(
                   kRuns, [] {},
                   [&] {
                       tree.forEachInOrder(
                           [](const Course& course) { bench::sink += course.title.size(); });
                   }),
               count);
        // Insert one: add new courses to a full tree; the setup rebuilds it outside the timer.
        report("avl_tree", "insert_one", count,
               bench::medianNanoseconds(
                   kRuns,
                   [&] {
                       tree = planner::CourseTree();
                       for (const Course& course : source)
                           tree.insert(course);
                   },
                   [&] {
                       for (const Course& course : extra)
                           tree.insert(course);
                   }),
               kExtra);

        // ---- std::map (red-black tree) ----
        std::map<std::string, Course> ordered;
        // Load: the same courses into std::map, keyed by course number.
        report("std_map", "load", count,
               bench::medianNanoseconds(
                   kRuns,
                   [&] {
                       input = source;
                       ordered.clear();
                   },
                   [&] {
                       for (Course& course : input) {
                           std::string key = course.number;
                           ordered.emplace(std::move(key), std::move(course));
                       }
                   }),
               count);
        // Lookup: the same shuffled keys, O(log n) each.
        report("std_map", "lookup", count,
               bench::medianNanoseconds(
                   kRuns, [] {},
                   [&] {
                       for (const std::string& key : lookups)
                           bench::sink += ordered.find(key)->second.line;
                   }),
               count);
        // Sorted list: std::map iterates in key order, like the tree's in-order walk.
        report("std_map", "sorted_list", count,
               bench::medianNanoseconds(
                   kRuns, [] {},
                   [&] {
                       for (const auto& entry : ordered)
                           bench::sink += entry.second.title.size();
                   }),
               count);
        // Insert one: new courses into a full map.
        report("std_map", "insert_one", count,
               bench::medianNanoseconds(
                   kRuns,
                   [&] {
                       ordered.clear();
                       for (const Course& course : source)
                           ordered.emplace(course.number, course);
                   },
                   [&] {
                       for (const Course& course : extra)
                           ordered.emplace(course.number, course);
                   }),
               kExtra);

        // ---- std::unordered_map (hash table) ----
        std::unordered_map<std::string, Course> hashed;
        // Load: the same courses into a hash table.
        report("std_unordered_map", "load", count,
               bench::medianNanoseconds(
                   kRuns,
                   [&] {
                       input = source;
                       hashed = std::unordered_map<std::string, Course>();
                   },
                   [&] {
                       for (Course& course : input) {
                           std::string key = course.number;
                           hashed.emplace(std::move(key), std::move(course));
                       }
                   }),
               count);
        // Lookup: O(1) on average, the hash table's strength.
        report("std_unordered_map", "lookup", count,
               bench::medianNanoseconds(
                   kRuns, [] {},
                   [&] {
                       for (const std::string& key : lookups)
                           bench::sink += hashed.find(key)->second.line;
                   }),
               count);
        // Sorted list: the hash table's weakness, since it has to sort first.
        report("std_unordered_map", "sorted_list", count,
               bench::medianNanoseconds(
                   kRuns, [] {},
                   [&] {
                       // No order to walk: copy pointers, sort them by number, then visit.
                       std::vector<const Course*> view;
                       view.reserve(hashed.size());
                       for (const auto& entry : hashed)
                           view.push_back(&entry.second);
                       std::sort(view.begin(), view.end(), [](const Course* a, const Course* b) {
                           return a->number < b->number;
                       });
                       for (const Course* course : view)
                           bench::sink += course->title.size();
                   }),
               count);
        // Insert one: new courses into a full hash table.
        report("std_unordered_map", "insert_one", count,
               bench::medianNanoseconds(
                   kRuns,
                   [&] {
                       hashed = std::unordered_map<std::string, Course>();
                       for (const Course& course : source)
                           hashed.emplace(course.number, course);
                   },
                   [&] {
                       for (const Course& course : extra)
                           hashed.emplace(course.number, course);
                   }),
               kExtra);

        // ---- Sorted std::vector with binary search ----
        std::vector<Course> sorted;
        // Load: append every course, then sort once, O(n log n).
        report("sorted_vector", "load", count,
               bench::medianNanoseconds(
                   kRuns,
                   [&] {
                       input = source;
                       sorted = std::vector<Course>();
                   },
                   [&] {
                       sorted.reserve(input.size());
                       for (Course& course : input)
                           sorted.push_back(std::move(course));
                       std::sort(sorted.begin(), sorted.end(), byNumber);
                   }),
               count);
        // Lookup: binary search with lower_bound, O(log n) each.
        report("sorted_vector", "lookup", count,
               bench::medianNanoseconds(
                   kRuns, [] {},
                   [&] {
                       for (const std::string& key : lookups) {
                           const auto at =
                               std::lower_bound(sorted.begin(), sorted.end(), key,
                                                [](const Course& course, const std::string& k) {
                                                    return course.number < k;
                                                });
                           bench::sink += at->line;
                       }
                   }),
               count);
        // Sorted list: the vector is already in order, so this is a plain loop.
        report("sorted_vector", "sorted_list", count,
               bench::medianNanoseconds(
                   kRuns, [] {},
                   [&] {
                       for (const Course& course : sorted)
                           bench::sink += course.title.size();
                   }),
               count);
        // Insert one: the vector's weakness, since each insert shifts later courses.
        report("sorted_vector", "insert_one", count,
               bench::medianNanoseconds(
                   kRuns,
                   [&] {
                       sorted = source;
                       std::sort(sorted.begin(), sorted.end(), byNumber);
                   },
                   [&] {
                       for (const Course& course : extra) {
                           // Binary search finds the spot in O(log n); the insert shifts O(n)
                           // courses.
                           sorted.insert(
                               std::upper_bound(sorted.begin(), sorted.end(), course, byNumber),
                               course);
                       }
                   }),
               kExtra);
    }
    return 0;
}
