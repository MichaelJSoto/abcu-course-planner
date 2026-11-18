// ============================================================================
// bench_common.hpp
// Programmer: Michael Soto
// Date: November 18, 2026
// Version: 2.4.0
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
//
// Intent:
//   Shared helpers for the benchmark programs: a timer that reports the median of repeated
//   runs, a sink that keeps the optimizer from deleting the work being timed, and generated
//   catalogs that look like real ones.
//
// Decision:
//   Every measurement is the median of several runs after one untimed warm-up run, because a
//   single run on a laptop is easily skewed by another process or a cold cache, and the median
//   ignores one bad run where the mean would not. Random data comes from std::mt19937 with a
//   fixed seed and simple arithmetic on its output, so every run and every compiler generates
//   the same catalogs.
// ============================================================================
#pragma once

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <random>
#include <set>
#include <string>
#include <vector>

#include "planner/course.hpp"

namespace bench {

/// Absorbs results so the compiler cannot prove the timed work is unused and remove it.
inline volatile std::uint64_t sink = 0;

/// Runs work() once untimed, then 'runs' times timed; returns the median in nanoseconds.
/// setup() runs before each call, outside the timer.
template <typename Setup, typename Work>
double medianNanoseconds(int runs, Setup&& setup, Work&& work) {
    std::vector<double> times;
    setup();
    work();  // warm-up: caches, allocator and branch predictors settle first
    for (int i = 0; i < runs; ++i) {
        setup();
        const auto start = std::chrono::steady_clock::now();
        work();
        const auto stop = std::chrono::steady_clock::now();
        times.push_back(std::chrono::duration<double, std::nano>(stop - start).count());
    }
    std::sort(times.begin(), times.end());
    return times[times.size() / 2];
}

/// A uniform integer in [0, bound) from the generator's raw output (same on every compiler).
inline std::uint32_t below(std::mt19937& random, std::uint32_t bound) {
    return static_cast<std::uint32_t>(random() % bound);
}

/// 'count' courses with unique numbers like "QXRT482" and 20 to 40 letter titles, in a
/// random order, with no prerequisites.
inline std::vector<planner::Course> makeCourses(std::size_t count, std::uint32_t seed) {
    std::mt19937 random(seed);
    std::set<std::string> used;
    std::vector<planner::Course> courses;
    courses.reserve(count);
    while (courses.size() < count) {
        std::string number;
        for (int i = 0; i < 4; ++i)
            number += static_cast<char>('A' + below(random, 26));
        for (int i = 0; i < 3; ++i)
            number += static_cast<char>('0' + below(random, 10));
        if (!used.insert(number).second) {
            continue;  // already taken; draw again
        }
        planner::Course course;
        course.number = number;
        const std::uint32_t length = 20 + below(random, 21);
        for (std::uint32_t i = 0; i < length; ++i) {
            course.title += static_cast<char>('a' + below(random, 26));
        }
        courses.push_back(std::move(course));
    }
    return courses;
}

/// Compiler and build description for the evidence files.
inline std::string compilerName() {
#if defined(_MSC_VER)
    return "MSVC " + std::to_string(_MSC_FULL_VER);
#elif defined(__clang__)
    return "Clang " + std::to_string(__clang_major__) + "." + std::to_string(__clang_minor__);
#elif defined(__GNUC__)
    return "GCC " + std::to_string(__GNUC__) + "." + std::to_string(__GNUC_MINOR__);
#else
    return "unknown compiler";
#endif
}

/// "Release" when assertions are compiled out, which is how the presets build Release.
inline const char* buildType() {
#if defined(NDEBUG)
    return "Release";
#else
    return "Debug (timings not meaningful)";
#endif
}

}  // namespace bench
