# Changelog

All notable changes to this project. Versions follow [Semantic Versioning](https://semver.org/).
Finding numbers (A1 to A12) refer to the Milestone One code review of the CS 300 original,
which is kept unchanged in `original/`.

## [2.4.4] - 2026-12-08

Comments only; no behavior changes, and the 2.4.0 measurements still apply.

The final round of instructor feedback asked for comments that tell a reader what the code is
doing, and said more is better than fewer. Every function already had a comment above it; this
release adds inline comments inside the longer bodies, so each step reads at a glance.

### Added
- A comment on each branch of the CSV state machine in `parseCsv`.
- Step comments in `parseCatalog` and `loadCatalogFile`, in each menu option, in `main`, and in
  `CourseTree::checkInvariants`.
- A comment on every timed operation in the three benchmarks, and step comments in
  `plot_benchmarks.py` and `run_benchmarks.ps1`.
- A comment on each job in the CI workflow.
- Step comments in the longer test cases and in the comment scanner in `test_headers.cpp`.

### Changed
- Version 2.4.4 in `CMakeLists.txt` and in the header of every file this release touched.

## [2.4.3] - 2026-12-01

Comments only; no behavior changes, and the 2.4.0 measurements still apply.

The Milestone Three feedback asked for comments wherever they are useful to someone reading
the code. A read-through of every comment above a function or test case found five that only
restated a name or leaned on the code around them.

### Changed
- `Menu` says what the class is responsible for: the catalog in use, replaced only after a
  clean load (A8).
- `rotateLeft` describes its own rotation instead of saying "Mirror of the above."
- `PrerequisiteGraph`: the default constructor says why it exists, and `numberOf` notes that
  the id accessors throw `std::out_of_range` for an id outside the graph.
- The `graphOf` test helper says why tests build graphs without the file loader.
- Both comments on the AVL height bound now give 1.4405 log2(n + 2), the figure the balance
  test checks; one said 1.44 and the other 1.45.

## [2.4.2] - 2026-11-22

Comments only; no behavior changes, and the 2.4.0 measurements still apply.

The Milestone One and Milestone Two feedback both asked for good comments in the code. The
headers were already documented, but about half of the function definitions in the `.cpp`
files and 79 of 82 test cases had no comment directly above them, while the CS 300 original
commented every function.

### Added
- A comment above every function definition in `src/`, `include/`, `bench/` and `tests/`:
  what it does, why, and its Big-O cost where that matters.
- A comment above every test case naming what it proves and the code review finding
  (A1 to A12) or narrative claim it backs.
- Docstrings for the remaining functions in `scripts/plot_benchmarks.py`.
- A test, "every function and test case has a comment directly above it", in
  `tests/test_headers.cpp`. It scans every project C++ file, so a new function without a
  comment fails CI the same way a missing header does. 83 test cases.

### Fixed
- In `src/menu.cpp`, the comment for option 3 sat above the wrong function. It now sits
  above `printCourse`.

## [2.4.1] - 2026-11-18

Documentation only; no behavior changes, and the 2.4.0 measurements still apply.

### Added
- A README in two parts: a guide for advisors (the menu, how to read options 4 and 5, the
  catalog format, and what each load error means) and a guide for developers (build and test in
  VS Code or a terminal, the layout, every algorithm with its cost, and a security table).
- The map below from each Milestone One code review finding to the release that closed it.
- Comments on the remaining undocumented public fields (`LoadIssue`, `CsvRecord`, `CsvIssue`).

### Code review findings

| Finding | Problem in CS 300 | Closed in | How |
|---|---|---|---|
| A1 | Only direct prerequisites were shown | 2.2.0 | Option 4 lists every prerequisite and the longest chain |
| A2 | No semester plan; an alphabetical list was labeled "sample schedule" | 2.3.0 | Option 5 builds a plan; option 2 relabeled |
| A3 | Counting courses copied the whole tree, O(*n*) | 2.0.0 | Running count, O(1) |
| A4 | Menu choices were bare literals and the file name was hard-coded | 2.0.0 | `MenuChoice` and a catalog argument |
| A5 | Header had no version or intent; loading called "expected" O(*n* log *n*) | 2.0.0 | Programmer, date, version, intent and decision headers, checked by a test |
| A6 | A prerequisite loop loaded as a valid catalog | 2.2.0 | Three-color DFS refuses it and prints the loop |
| A7 | A repeated course number was dropped without a word | 2.1.0 | The file is refused, naming both lines |
| A8 | A failed reload erased the good catalog | 2.1.0 | Parse into a new catalog, swap only on success |
| A9 | Splitting on every comma broke quoted titles | 2.0.0 | RFC 4180 parser |
| A10 | A line starting with a comma became a course with no number | 2.1.0 | Every number is validated |
| A11 | Raw `new` and `delete` | 2.0.0 | `std::unique_ptr` ownership |
| A12 | One file, no build script, no tests | 2.0.0 | CMake, doctest (82 tests by 2.3.0), CI on two compilers |

## [2.4.0] - 2026-11-18

The data structure choice is measured instead of assumed. See `docs/BENCHMARKS.md`.

### Added
- `bench/structures.cpp`: my AVL tree against `std::map`, `std::unordered_map` and a sorted
  `std::vector` on catalogs of 1,000 to 100,000 courses, timing load, lookup, listing in order
  and adding one course to a loaded catalog. Median of 7 runs after a warm-up, Release build.
- `bench/graph_scaling.cpp`: graph build, cycle detection, chain depths and the semester plan
  on generated catalogs of 1,000 to 100,000 courses, each divided by its claimed Big-O cost.
- `bench/recursion_probe.cpp`: the rejected recursive search, run as its own process so the
  chain length where it overflows the stack can be recorded.
- `scripts/run_benchmarks.ps1` saves every result in `docs/evidence/`, and
  `scripts/plot_benchmarks.py` draws light and dark charts in `docs/images/` from them.
- `docs/BENCHMARKS.md`: the Big-O table next to the measured numbers, and what they mean.

### Findings
- At 100,000 courses the sorted vector loads, looks up and lists faster than both trees, but
  adding one course to it costs 221,901.7 ns against 712.5 ns for the AVL tree, because it
  shifts every later course. The hash table looks up fastest but lists 37 times slower than the
  AVL tree, because it has to sort first.
- My AVL tree looks courses up 31% faster than `std::map` and loads 28% slower.
- The AVL tree stays within 13 times of the fastest structure on every operation; each
  alternative has one operation where it is hundreds of times slower than the best. It stays.

## [2.3.0] - 2026-11-18

The planner now answers "what should a student take, and when?" The option CS 300 labeled
"Here is a sample schedule" printed an alphabetical list; this release builds a real one (A2).

### Added
- `planSemesters()`: Kahn's topological sort with a per-term limit and a priority queue that
  takes the course with the longest chain still waiting on it first (a greedy rule in the
  family of Hu's level schedule). O(V log V + E). Courses a student already completed, and
  everything they require, count as done.
- A lower bound with every plan: the longer of the remaining courses divided by the limit
  (rounded up) and the longest remaining chain. When the plan meets it, the plan is provably
  the shortest possible, and the menu says so; otherwise the menu says how many terms longer
  than the best the plan could be. Scheduling under a per-term limit is NP-complete in
  general (Ullman, 1975), so the greedy rule is a deliberate trade of exactness for speed.
- `chainHeights()` on the graph, the mirror of `chainDepths()`, sharing one memoized search.
- `exactShortestPlanLength()`: breadth-first search over every set of completed courses,
  limited to 16 courses, used only to measure the greedy rule.
- `bench/plan_quality.cpp` and `docs/evidence/plan_quality.json`: on 216,000 random loop-free
  catalogs of 4 to 12 courses, the default rule matched the exact optimum in 215,952, lost one
  term in 48 and never lost more than one; the lower bound proved 209,161 plans shortest.
- Menu option 5, Build Semester Plan: asks for the most courses per term (1 to 6, default 3)
  and any completed courses, then prints each term. The ABCU catalog takes 6 terms at 3 per
  term, which the lower bound proves is the shortest possible.
- 13 more tests (82 in all), including 600 random catalogs checked against the exact search
  and two catalogs where a greedy rule loses a term.

### Changed
- Ties between equally long chains go to the course that more courses are waiting on. Breaking
  ties by course number lost a term 165 times on the same 216,000 catalogs, against 48.
- Option 2 now says "Here is the course list, in alphanumeric order" (A2).

## [2.2.0] - 2026-11-18

Prerequisites become a directed graph, so the planner can see past a course's direct
prerequisites and can tell when a catalog could never be finished.

### Added
- `PrerequisiteGraph`: vertices in course-number order and two adjacency lists per course
  (what it requires and what it unlocks), built in O(V + E) when a catalog loads.
- Cycle detection by three-color depth-first search, O(V + E). A catalog with a prerequisite
  loop is refused, and the message spells out the loop course by course, for example "CSCI200
  requires CSCI300, which requires CSCI200" (A6). CS 300 loaded that file and reported success.
- Chain depths by memoized depth-first search: each course's longest prerequisite chain is
  computed once and reused, O(V + E) for the whole catalog.
- Menu option 4, Print All Prerequisites: every course a student must finish before the chosen
  one, directly or indirectly, in an order that can be followed term by term, plus the longest
  chain, which is the fewest terms the course can take (A1). CS 300 showed direct
  prerequisites only.
- Ten graph tests and three menu tests (69 in all): the ABCU answers worked by hand, a loop
  behind a tail, a 20-level ladder of shared prerequisites, and a 100,000-course chain with and
  without a loop.

### Changed
- Every graph search uses an explicit stack instead of recursion. A recursive version of the
  same search crashed with a stack overflow on a 15,000-course chain in a Debug build and on a
  25,000-course chain in Release (measured in 2.4.0, `docs/evidence/recursion_probe.csv`); the
  explicit stack handles 100,000.

## [2.1.0] - 2026-11-18

The catalog file is now treated as untrusted input. Any problem refuses the whole file, every
problem is reported at once with its line number, and a refused file can no longer cost the
advisor the catalog already in use.

### Added
- Validation of every line: a course number must be 2 to 4 letters and 3 digits, a title must
  be present, at most 120 characters, valid UTF-8, and free of control characters, and every
  prerequisite must be a well-formed number that is not the course itself.
- A repeated course number refuses the file and names both lines. CS 300 silently kept the
  first line and dropped the second, revised title included (A7).
- A line with no course number refuses the file. CS 300 loaded it as a course named "" that
  printed first in the list (A10).
- Titles containing escape sequences, other C0 or C1 control characters, malformed UTF-8 or
  text-direction overrides are refused, because printing them could rewrite the advisor's
  terminal (CWE-150).
- Limits: 1 MiB per file, 5,000 courses, 1,024 bytes per line and 12 prerequisites per course.
- The four bad input files from the Milestone One code review are regression tests.
- 16 more tests (56 in all).

### Changed
- A failed load leaves the catalog in use untouched (A8). The new file is parsed into a
  separate catalog that is swapped in only after every check passes; CS 300 cleared the good
  tree before the new file was even opened.
- A line with fewer than two values is now an error instead of a skipped line with a warning,
  so a course can no longer disappear from a catalog that reports success.
- Typed text is only repeated back when it is short and safe, so a pasted escape sequence
  cannot reach the terminal through an error message.
- The menu prints at most 20 load errors and a count of the rest.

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
