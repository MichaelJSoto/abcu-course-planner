// ============================================================================
// course.hpp
// Programmer: Michael Soto
// Date: November 18, 2026
// Version: 2.0.0
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
// Origin: the Course struct in ProjectTwo.cpp (CS 300 Project Two, June 2026).
//
// Intent:
//   Define the one record that every part of the planner shares: a course number, its
//   title, and the course numbers it requires.
//
// Decision:
//   The struct stays a plain aggregate, as it was in CS 300, so the tree, the standard
//   containers in the benchmark, and the graph can all store the same thing. One field is
//   new: the line the course came from, so every error message can point an advisor at the
//   exact line of the catalog file to fix.
// ============================================================================
#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace planner {

/// One course in the catalog.
///
/// Keeping the prerequisites in an inner vector lets one course carry any number of them
/// without changing the rest of the design (carried over from CS 300).
struct Course {
    /// Unique key and sort key, for example "CSCI300".
    std::string number;
    /// Readable title, for example "Introduction to Algorithms".
    std::string title;
    /// Course numbers this course requires, in file order.
    std::vector<std::string> prerequisites;
    /// Catalog line that defined the course (0 if built in code).
    std::size_t line = 0;
};

}  // namespace planner
