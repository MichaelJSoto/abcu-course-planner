// ============================================================================
// test_course_tree.cpp
// Programmer: Michael Soto
// Date: November 22, 2026
// Version: 2.4.4
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
//
// Intent:
//   Prove the AVL tree correct: lookups, duplicates, sorted order, the running count, the
//   height bound, and every AVL rule after every single insertion.
//
// Decision:
//   std::map is the reference answer. Random insertions are checked against it with a fixed
//   seed, so a failure is repeatable, and sorted insertion is tested on its own because it
//   is the input that ruins an unbalanced tree and the shape of the real ABCU catalog.
// ============================================================================
#include <algorithm>
#include <cmath>
#include <map>
#include <random>
#include <string>
#include <vector>

#include "doctest.h"
#include "planner/course_tree.hpp"

using planner::Course;
using planner::CourseTree;

namespace {

// A course with just a number and a title, which is all the tree needs for its tests.
Course makeCourse(const std::string& number, const std::string& title = "Title") {
    Course course;
    course.number = number;
    course.title = title;
    return course;
}

// Course numbers like CSCI00042, so string order matches numeric order.
std::string numberFor(int value) {
    std::string digits = std::to_string(value);
    return "CSCI" + std::string(5 - digits.size(), '0') + digits;
}

}  // namespace

// Edge case: every operation, including the invariant check, must handle a null root.
TEST_CASE("an empty tree finds nothing and has size and height zero") {
    const CourseTree tree;
    CHECK(tree.empty());
    CHECK(tree.size() == 0);
    CHECK(tree.height() == 0);
    CHECK(tree.find("CSCI100") == nullptr);
    CHECK(tree.inOrder().empty());
    CHECK(tree.checkInvariants());
}

// insert returns a pointer to the stored course, not to its argument; the loader keeps it
// to name the first line when a number repeats.
TEST_CASE("insert then find returns the stored course") {
    CourseTree tree;
    const auto [stored, inserted] = tree.insert(makeCourse("CSCI200", "Data Structures"));
    CHECK(inserted);
    REQUIRE(stored != nullptr);
    CHECK(stored->title == "Data Structures");
    const Course* found = tree.find("CSCI200");
    REQUIRE(found != nullptr);
    CHECK(found == stored);
    CHECK(tree.find("CSCI201") == nullptr);
}

// The tree keeps the first course, so the loader can report the repeat (finding A7).
TEST_CASE("a duplicate number leaves the tree unchanged and returns the first course") {
    CourseTree tree;
    tree.insert(makeCourse("CSCI100", "Introduction to Computer Science"));
    const auto [existing, inserted] = tree.insert(makeCourse("CSCI100", "Revised title"));
    CHECK_FALSE(inserted);
    REQUIRE(existing != nullptr);
    CHECK(existing->title == "Introduction to Computer Science");
    CHECK(tree.size() == 1);
}

// Option 2 relies on this: the walk itself sorts the catalog in O(n).
TEST_CASE("the in-order walk lists courses in alphanumeric order") {
    CourseTree tree;
    for (const char* number :
         {"MATH201", "CSCI300", "CSCI350", "CSCI101", "CSCI100", "CSCI301", "CSCI400", "CSCI200"}) {
        tree.insert(makeCourse(number));
    }
    std::vector<std::string> order;
    tree.forEachInOrder([&order](const Course& course) { order.push_back(course.number); });
    CHECK(order == std::vector<std::string>{"CSCI100", "CSCI101", "CSCI200", "CSCI300", "CSCI301",
                                            "CSCI350", "CSCI400", "MATH201"});
    CHECK(tree.inOrder().size() == 8);
}

// The ABCU file arrives nearly sorted, the worst case for an unbalanced tree.
TEST_CASE("sorted insertion stays balanced (a plain BST would become a list)") {
    CourseTree tree;
    const int count = 4096;
    for (int i = 0; i < count; ++i) {
        tree.insert(makeCourse(numberFor(i)));
    }
    CHECK(tree.size() == static_cast<std::size_t>(count));
    CHECK(tree.checkInvariants());
    // AVL height is below 1.4405 log2(n + 2); a plain BST here would be 4,096 levels tall.
    const double bound = 1.4405 * std::log2(static_cast<double>(count) + 2.0);
    CHECK(tree.height() <= static_cast<int>(bound));
    CHECK(tree.height() == 13);  // 4,096 = 2^12 keys inserted in order fill 13 levels
}

// std::map is a trusted reference: 2,000 random inserts must agree with it at every step.
TEST_CASE("random insertions match std::map and keep every AVL rule after each insert") {
    std::mt19937 random(300);  // fixed seed: a failure repeats exactly
    std::uniform_int_distribution<int> pick(0, 4999);
    CourseTree tree;
    std::map<std::string, std::string> reference;
    // Insert into both; a repeated number must be refused by both, keeping the first title.
    for (int i = 0; i < 2000; ++i) {
        const std::string number = numberFor(pick(random));
        const std::string title = "T" + std::to_string(i);
        const bool expected = reference.emplace(number, title).second;
        const auto [stored, inserted] = tree.insert(makeCourse(number, title));
        REQUIRE(inserted == expected);
        REQUIRE(stored->title == reference.at(number));
        REQUIRE(tree.size() == reference.size());
        REQUIRE(tree.checkInvariants());
    }
    // Afterward the tree's in-order walk must list exactly the map's keys, in the same order.
    std::vector<std::string> fromTree;
    tree.forEachInOrder([&fromTree](const Course& course) { fromTree.push_back(course.number); });
    std::vector<std::string> fromMap;
    for (const auto& entry : reference) {
        fromMap.push_back(entry.first);
    }
    CHECK(fromTree == fromMap);
    // And every possible number is found in the tree exactly when the map has it.
    for (int i = 0; i < 5000; ++i) {
        const std::string number = numberFor(i);
        CHECK((tree.find(number) != nullptr) == (reference.count(number) == 1));
    }
}

// unique_ptr ownership means a move keeps the same nodes, so no course is copied.
TEST_CASE("moving a tree hands over every course without copying") {
    CourseTree tree;
    tree.insert(makeCourse("CSCI100"));
    tree.insert(makeCourse("CSCI200"));
    const Course* before = tree.find("CSCI200");
    CourseTree moved = std::move(tree);
    CHECK(moved.size() == 2);
    CHECK(moved.find("CSCI200") == before);  // the same node, not a copy
    CHECK(moved.checkInvariants());
}
