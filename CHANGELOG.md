# Changelog

All notable changes to this project. Versions follow [Semantic Versioning](https://semver.org/).
Finding numbers (A1 to A12) refer to the Milestone One code review of the CS 300 original,
which is kept unchanged in `original/`.

## [2.0.0] - 2026-11-18

The single 514-line `ProjectTwo.cpp` becomes a tested library and program built with CMake.
The menu, its wording and its results are unchanged for a valid catalog.

### Added
- `planner_core`, a static library with one module per job: `csv`, `course_tree`, `catalog`,
  `menu` and `text`. The `abcu_planner` program and the tests link the same library.
- An RFC 4180 CSV parser. A quoted title such as "Software Design, Testing, and Security" now
  stays one field; CS 300 split it on every comma into two fake prerequisites (A9). Malformed
  quoting is refused with a line number, and each record has a byte limit and a field limit.
- CMake build with presets for VS Code (MSVC Debug, Release and AddressSanitizer) and Linux
  (GCC with AddressSanitizer and UBSan). Warnings are errors on both compilers.
- 40 doctest unit tests (A12), including every AVL rule checked after each of 2,000 random
  insertions against `std::map`, a 4,096-course sorted insertion, and a replay of the CS 300
  sample session.
- A test that fails the build when a source file lacks its header or any file uses an em or
  en dash.
- GitHub Actions: Windows with MSVC, and Ubuntu with GCC and the sanitizers.
- `CONTRIBUTING.md` and a pull request template.

### Changed
- Tree nodes are owned by `std::unique_ptr`; there is no raw `new` or `delete` left (A11).
- The tree keeps a running count, so the course count is O(1). CS 300 copied a pointer to
  every course into a vector to count them, which is O(n) time and memory (A3).
- Menu choices are named constants, and the catalog file can be given on the command line
  instead of being hard-coded (A4).
- Every file has a header with programmer, date, version, intent and decision, and the CS 300
  comments (the AVL reasoning, the rotation drawings, the getline choice) are carried into the
  modules that replaced them (A5).
- Load problems are returned as data with line numbers instead of being printed from inside
  the loader, so tests can check every message.
