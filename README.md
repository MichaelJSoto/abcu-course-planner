# ABCU Course Planner

A command-line course planner for ABCU's academic advisors. It loads the Computer Science
catalog, checks that the catalog could actually be completed, lists every course a student
needs before a given course, and builds a term-by-term plan that says when it is the shortest
plan possible.

It is the enhanced version of my CS 300 Project Two (June 2026), rebuilt for the CS 499 Computer
Science Capstone as the algorithms and data structures artifact. The original program is kept
unchanged in [`original/`](original/), and [`CHANGELOG.md`](CHANGELOG.md) maps every finding
from the Milestone One code review (A1 to A12) to the change that closed it.

- [For advisors](#for-advisors): what the planner does and how to read its answers
- [For developers](#for-developers): building, testing, the algorithms and their costs
- [Benchmarks](docs/BENCHMARKS.md): the data structure choice, measured

---

## For advisors

### Start the planner

Double-click `abcu_planner.exe`, or run it from a terminal. To start with a different catalog,
name it after the program: `abcu_planner.exe fall_catalog.csv`.

```
   1. Load Data Structure.
   2. Print Course List.
   3. Print Course.
   4. Print All Prerequisites.
   5. Build Semester Plan.
   9. Exit
```

Type a number and press Enter. Options 1, 2, 3 and 9 work as they did in the CS 300 version;
options 4 and 5 are new.

| Option | What it answers |
|---|---|
| 1. Load Data Structure | Reads the catalog. Press Enter for the default `abcu_catalog.csv`. |
| 2. Print Course List | Every course, in alphanumeric order. |
| 3. Print Course | One course's title and its direct prerequisites. |
| 4. Print All Prerequisites | Every course a student must finish first, directly or through other courses, in an order they can be taken, and the longest chain. |
| 5. Build Semester Plan | A term-by-term plan for the courses a student still needs. |

Course numbers can be typed in any case: `csci400` finds CSCI400.

### Every prerequisite, not just the direct ones (option 4)

```
What course do you want the full prerequisite list for? csci400
CSCI400, Large Software Development
Every course a student must finish first, in an order they can be taken (7 courses):
  CSCI100, Introduction to Computer Science
  MATH201, Discrete Mathematics
  CSCI101, Introduction to Programming in C++
  CSCI200, Data Structures
  CSCI301, Advanced Programming in C++
  CSCI300, Introduction to Algorithms
  CSCI350, Operating Systems
Longest chain (6 courses, so at least 6 terms): CSCI100 -> CSCI101 -> CSCI200 -> CSCI300 -> CSCI350 -> CSCI400
```

The longest chain matters most when advising: no student can reach CSCI400 in fewer terms than
that chain has courses, however many courses they take at once.

### A semester plan (option 5)

The planner asks for the most courses per term (1 to 6; Enter means 3) and for any courses the
student already finished. Finishing a course counts its prerequisites as finished too.

```
Most courses per term (1 to 6, press Enter for 3):
Courses already completed, separated by commas (press Enter for none): csci101
Counted as completed, with their prerequisites (2): CSCI100, CSCI101
Semester plan, at most 3 courses per term:
Term 1
  CSCI200, Data Structures
  MATH201, Discrete Mathematics
  CSCI301, Advanced Programming in C++
Term 2
  CSCI300, Introduction to Algorithms
Term 3
  CSCI350, Operating Systems
Term 4
  CSCI400, Large Software Development
6 courses in 4 terms. No plan can use fewer than 4 terms, so this plan is the shortest possible.
```

The last line is a guarantee, not a guess. When a plan cannot be proved shortest, the planner
says how many terms longer than the best plan it could be. On 216,000 random catalogs it was
never more than one term longer ([measurements](docs/BENCHMARKS.md#semester-plan-quality)).

### The catalog file

One course per line: the course number, the title, then any prerequisites.

```
CSCI300,Introduction to Algorithms,CSCI200,MATH201
CSCI330,"Software Design, Testing, and Security",CSCI200
```

A title that contains a comma goes in double quotes. The planner refuses the whole file, and
keeps any catalog already loaded, when it finds a problem. Every problem is listed with its line
number, so the file can be fixed in one pass:

| Message | What to fix |
|---|---|
| `has no course number` | The line starts with a comma. |
| `has course number "...", which is not 2 to 4 letters followed by 3 digits` | A typo in the number, such as CSCI30. |
| `has a course number but no title` / `has no title` | Add the title after the first comma. |
| `repeats course number CSCI100, first defined on line 1` | The same course appears twice; keep one line. |
| `lists prerequisite CSCI150 for CSCI200, which is not a course in the file` | Add the missing course or correct the number. |
| `starts a prerequisite loop: CSCI200 requires CSCI300, which requires CSCI200` | Courses that require each other can never be finished; remove one requirement. |
| `has a title that contains a control character` | The title has hidden characters, often from a copy and paste; retype it. |
| `has a double quote inside a field that is not quoted` | Put the whole title in quotes and double any quote inside it. |

---

## For developers

### Build and test

You need a C++17 compiler and CMake 3.22 or newer. On Windows the MSVC compiler that comes with
Visual Studio 2022 or its Build Tools is enough; the editor can be VS Code.

**VS Code** (the repository recommends the C/C++ and CMake Tools extensions): open the folder,
choose the **MSVC Debug** preset, then **Build** and **Run CTest** from the status bar.

**Terminal** (Developer PowerShell):

```
cmake --preset msvc-debug
cmake --build --preset msvc-debug
ctest --preset msvc-debug
build\msvc-debug\abcu_planner.exe
```

Other presets: `msvc-release` (use for benchmarks), `msvc-asan` (AddressSanitizer), and on Linux
`gcc-sanitize` (AddressSanitizer and UBSan) and `gcc-release`. GitHub Actions builds every push
on Windows with MSVC and on Ubuntu with GCC and both sanitizers, with warnings as errors.

The unit tests use [doctest](https://github.com/doctest/doctest) 2.5.3 (MIT license), kept as a
single header in `third_party/doctest/`. There are 83 test cases, including a replay of the CS 300
sample session, all five bad input files from the code review, and 600 random catalogs checked
against an exact search.

### Layout

| Path | What it holds |
|---|---|
| `include/planner/`, `src/` | The `planner_core` library: `csv`, `text`, `course_tree`, `catalog`, `graph`, `semester_plan`, `menu`; `main.cpp` is the program |
| `tests/` | doctest unit tests and the bad-input fixtures from the code review |
| `bench/` | Benchmark and measurement programs |
| `scripts/` | `run_benchmarks.ps1` (saves results) and `plot_benchmarks.py` (draws charts) |
| `docs/` | [`BENCHMARKS.md`](docs/BENCHMARKS.md), the evidence files and the charts |
| `data/abcu_catalog.csv` | The ABCU catalog SNHU supplied for CS 300, byte for byte |
| `original/` | The CS 300 submission, unchanged |

### Algorithms and their costs

*n* or *V* is the number of courses and *E* the number of prerequisite links.

| Task | Algorithm | Time | Where |
|---|---|---|---|
| Read the CSV | Four-state RFC 4180 machine, one pass | O(bytes) | `csv.cpp` |
| Store and find courses | AVL tree on `std::unique_ptr`, running count | O(log *n*) insert and find, O(1) count, O(*n*) in-order list | `course_tree.cpp` |
| Build the graph | Adjacency lists both ways, vertices in course-number order | O(*V* + *E*) expected | `graph.cpp` |
| Detect a loop | Three-color depth-first search, explicit stack, reports the loop | O(*V* + *E*) | `graph.cpp` |
| Chain depth and height | Memoized depth-first search | O(*V* + *E*) for all courses | `graph.cpp` |
| Every prerequisite | Depth-first search that expands each course once | O(*V* + *E*) | `graph.cpp` |
| Semester plan | Kahn's topological sort, priority queue by longest remaining chain, then most unlocks | O(*V* log *V* + *E*) | `semester_plan.cpp` |
| Lower bound on terms | max(ceil(remaining / limit), longest chain) | O(*V*) | `semester_plan.cpp` |
| Exact plan (tests only) | Breadth-first search over sets of finished courses | O(2^*V*), 16 courses at most | `semester_plan.cpp` |

Finding the fewest terms under a per-term limit is NP-complete in general (Ullman, 1975), so the
planner trades exactness for speed and reports the lower bound so the trade is visible. The
[benchmarks](docs/BENCHMARKS.md) show how close the greedy plan comes and why the AVL tree
stayed.

### Security

The catalog file and everything typed at the menu are treated as untrusted input.

| Risk | Defense | Tested in |
|---|---|---|
| A malformed quote silently changes which course requires which | Strict RFC 4180 parsing; malformed quoting is refused with its line | `test_csv.cpp` |
| A huge or endless file exhausts memory or time | 1 MiB per file, 1,024 bytes per line, 5,000 courses, 12 prerequisites per course | `test_catalog.cpp` |
| A title with escape sequences rewrites the advisor's terminal (CWE-150) | Control characters, malformed UTF-8 and text-direction overrides are refused; typed text is echoed only when safe | `test_text.cpp`, `test_catalog.cpp`, `test_menu.cpp` |
| A duplicate or missing course number corrupts the catalog quietly | The whole file is refused, with both line numbers for a duplicate | `test_catalog.cpp` |
| A prerequisite loop makes a program impossible to finish | Loops are refused and spelled out course by course | `test_graph.cpp` |
| A bad reload destroys the good catalog | The new file is parsed separately and swapped in only after every check passes | `test_menu.cpp` |
| Memory errors | `std::unique_ptr` ownership, no raw `new` or `delete`; AddressSanitizer and UBSan in CI | CI `linux-gcc-sanitizers` job |
| A very long prerequisite chain overflows the stack | Every graph search keeps its own stack | `test_graph.cpp` (100,000-course chain) |

### Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md) for the branch, review and code standards. Every change
reaches `main` through a pull request that states the problem, the decision and its
alternatives, the Big-O cost, the tests and the security effect.

## References

Kahn, A. B. (1962). Topological sorting of large networks. *Communications of the ACM, 5*(11),
558-562. https://doi.org/10.1145/368996.369025

Ullman, J. D. (1975). NP-complete scheduling problems. *Journal of Computer and System Sciences,
10*(3), 384-393. https://doi.org/10.1016/S0022-0000(75)80008-0
