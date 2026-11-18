# Benchmarks

The CS 300 version of this planner chose an AVL tree on paper, from Big-O analysis alone. This
page measures that choice. Every number here comes from a file in [`evidence/`](evidence/), and
the steps under [Reproduce](#reproduce) produce them again.

Measured November 18, 2026 on an AMD Ryzen AI 9 365 laptop with 31 GB of memory, Windows 11
Home, MSVC 19.44 (`msvc-release` preset, `/O2`), one thread. Each figure is the median of 7
timed runs after one untimed warm-up run. Below 10,000 courses a whole run takes less than a
millisecond, so those points are noisier than the large ones; read the trend, not one point.

## Four data structures

The catalog generator makes unique course numbers like `QXRT482` with 20 to 40 letter titles,
in random order. Every structure stores the same `Course` records.

![Four data structures on catalogs of 1,000 to 100,000 courses](images/benchmark-structures-light.png#gh-light-mode-only)
![Four data structures on catalogs of 1,000 to 100,000 courses](images/benchmark-structures-dark.png#gh-dark-mode-only)

### What Big-O predicts

| Operation | AVL tree (mine) | `std::map` | `std::unordered_map` | sorted vector |
|---|---|---|---|---|
| Load *n* courses | O(*n* log *n*) | O(*n* log *n*) | O(*n*) expected | O(*n* log *n*), one sort |
| Look up one course | O(log *n*) | O(log *n*) | O(1) expected, O(*n*) worst | O(log *n*), binary search |
| List in course-number order | O(*n*) | O(*n*) | O(*n* log *n*), must sort first | O(*n*) |
| Add one course to a loaded catalog | O(log *n*) | O(log *n*) | O(1) expected | O(*n*), shifts every later course |
| Memory | O(*n*), two child pointers and a height per node | O(*n*), three pointers and a color per node | O(*n*) plus a bucket array | O(*n*), contiguous |

### What was measured at 100,000 courses

Nanoseconds per course (per insertion for the last row). Lower is faster; the fastest in each
row is in bold.

| Operation | AVL tree (mine) | `std::map` | `std::unordered_map` | sorted vector |
|---|---|---|---|---|
| Load | 453.7 | 353.4 | **167.7** | 332.2 |
| Look up | 274.1 | 394.5 | **73.0** | 198.9 |
| List in order | 10.1 | 67.1 | 378.3 | **0.8** |
| Add one course | 712.5 | 609.5 | **218.5** | 221,901.7 |

### What the measurements mean

- **Big-O predicted the shape.** The hash table looks courses up fastest but has no order, so
  listing it means sorting it: 378.3 ns per course, 37 times the AVL tree's 10.1. The sorted
  vector must shift every later course to add one, so one insertion into a 100,000-course
  catalog cost 221,901.7 ns, 311 times the AVL tree's 712.5.
- **Big-O did not predict the constants.** The sorted vector beat both trees at loading,
  looking up and listing, even though all three share the same Big-O for lookups, because its
  courses sit next to each other in memory and the processor's cache does the rest. Between the
  two balanced trees, my AVL tree looked courses up 31% faster than `std::map` (274.1 against
  394.5 ns) and loaded 28% slower (453.7 against 353.4 ns). That matches how the two trees are
  built: AVL keeps every subtree's heights within one of each other, so its paths are shorter,
  and it rotates more often during insertion to keep them that way.
- **The decision.** The planner keeps the AVL tree. It is never the fastest, but on every
  operation it stays within 13 times of the fastest structure (its worst case is listing, 10.1
  against 0.8 ns per course). Each alternative has one operation where it falls apart: the
  hash table lists 473 times slower than the best, and the sorted vector adds a course about
  1,000 times slower than the best. At the loader's limit of 5,000 courses every structure
  loads in under 1.5 ms ([`evidence/benchmark_structures.csv`](evidence/benchmark_structures.csv)),
  so an advisor would never notice the difference; a catalog that is edited in place would.

## Graph algorithms

Generated catalogs of 1,000 to 100,000 courses, where each course requires 0 to 3 of the 50
courses before it. Each time is divided by the work its Big-O claims, so a claim that holds
gives a flat line; a hidden extra factor of *n* would climb about 100 times across the chart.

![Time per unit of claimed work as the catalog grows 100 times](images/benchmark-graph-light.png#gh-light-mode-only)
![Time per unit of claimed work as the catalog grows 100 times](images/benchmark-graph-dark.png#gh-dark-mode-only)

| Operation | Claimed cost | Time at 100,000 courses and 148,378 links | Spread of ns per unit, 1,000 to 100,000 |
|---|---|---|---|
| Build the graph | O(*V* + *E*) expected | 63.9 ms | 4.2 times |
| Find a loop (three-color DFS) | O(*V* + *E*) | 1.0 ms | 4.7 times |
| Chain depths (memoized DFS) | O(*V* + *E*) | 1.0 ms | 3.6 times |
| Semester plan, 5 per term | O(*V* log *V* + *E*) | 30.8 ms | 3.8 times |

None of the four climbs steadily: each cost per unit rises from the smallest catalogs (which
fit in the processor's cache) and then levels off or falls, which is consistent with the
claimed Big-O and with memory effects, not with a missing factor of *n*.

## Semester plan quality

Finding the fewest terms under a per-term limit is NP-complete in general, so the planner uses
a greedy rule and reports a lower bound with every plan. On 216,000 random loop-free catalogs
of 4 to 12 courses, small enough to solve exactly
([`evidence/plan_quality.json`](evidence/plan_quality.json)):

| Tie-break rule | Matched the optimum | Lost one term | Lost more than one | Proved shortest by the bound |
|---|---|---|---|---|
| Most unlocks first (default) | 215,952 | 48 | 0 | 209,161 |
| Lower course number first | 215,835 | 165 | 0 | 209,057 |

## Why the graph code avoids recursion

A textbook recursive depth-first search uses one stack frame per course on the current path.
`bench/recursion_probe.cpp` runs that version on a chain of *N* courses
([`evidence/recursion_probe.csv`](evidence/recursion_probe.csv)). It finished at 10,000 courses
and crashed with a stack overflow at 15,000 in a Debug build; in Release it finished at 20,000
and crashed at 25,000. The planner's searches keep their own stack and pass a test on a
100,000-course chain.

## Reproduce

From a Developer PowerShell in the repository root:

```
cmake --preset msvc-release
cmake --build --preset msvc-release
cmake --preset msvc-debug
cmake --build --preset msvc-debug
powershell -ExecutionPolicy Bypass -File scripts\run_benchmarks.ps1
python scripts\plot_benchmarks.py
```

The second script needs matplotlib. Timings will differ on another machine; the comparisons
between structures should not.
