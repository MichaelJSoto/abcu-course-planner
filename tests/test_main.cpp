// ============================================================================
// test_main.cpp
// Programmer: Michael Soto
// Date: November 18, 2026
// Version: 2.0.0
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
//
// Intent:
//   Provide main() for the unit test program.
//
// Decision:
//   doctest generates main() in exactly one file; every other test file only includes the
//   header, so the tests compile quickly and share one runner that CTest calls.
// ============================================================================
#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include "doctest.h"
