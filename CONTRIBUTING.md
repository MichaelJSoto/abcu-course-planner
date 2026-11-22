# Contributing to the ABCU Course Planner

Thank you for helping. This guide covers how to build the project, how a change moves from a
branch to `main`, and the standards every pull request is reviewed against.

## Set up

You need a C++17 compiler and CMake 3.22 or newer. On Windows, the MSVC compiler that installs
with Visual Studio 2022 (or its free Build Tools) is enough; you do not have to open Visual
Studio itself.

**In VS Code** (with the C/C++ and CMake Tools extensions, which the repository recommends):

1. Open the repository folder.
2. Pick the **MSVC Debug** configure preset when CMake Tools asks (or from the status bar).
3. Use **Build** and then **Run CTest** from the status bar.

**From a terminal** (a Developer PowerShell or Developer Command Prompt on Windows):

```
cmake --preset msvc-debug
cmake --build --preset msvc-debug
ctest --preset msvc-debug
```

On Linux, use the `gcc-sanitize` preset instead. The whole test suite takes a few seconds.

## How a change reaches `main`

1. Branch from `main` with a short, descriptive name: `feature/<topic>` or `fix/<topic>`.
2. Keep each branch to one idea. A reviewer should be able to read the whole diff in one sitting.
3. Before you push, run the same checks CI runs: build with `msvc-debug` (warnings are errors),
   run `ctest`, and run the `msvc-asan` preset once.
4. Open a pull request. The template asks for the problem, the decision you made and the
   alternatives you rejected, the Big-O cost of any new algorithm, how you tested it, and what it
   changes for security. That write-up is the record future maintainers will read, so give the
   reasons, not just the result.
5. CI must pass on both Windows and Ubuntu, and one review must approve, before the branch is
   merged.

## Code standards

**Every file starts with a header** that names the programmer, date and version, and states the
file's intent and the main decision behind it. A test (`tests/test_headers.cpp`) fails the build
when a header is missing.

```cpp
// ============================================================================
// file_name.cpp
// Programmer: Your Name
// Date: Month Day, Year
// Version: 2.0.0
//
// Intent:
//   What problem this file solves, in two or three sentences.
//
// Decision:
//   The design choice a reader would otherwise question, and why it was made.
// ============================================================================
```

**Comments explain why.** Document every public class and function in its header file, and
comment the reasoning behind any step a reader might question (a rotation, a limit, an order of
checks). Do not narrate what the next line obviously does.

**Every function and test case has a comment directly above it**, in the `.cpp` files too: what
it does and why, with its Big-O cost where that matters. For a test, name what it proves and
the code review finding it covers. A test in `tests/test_headers.cpp` fails when one is
missing.

**Memory is owned, never managed by hand.** No raw `new` or `delete`. Use `std::unique_ptr`,
standard containers and references.

**Input is untrusted.** Anything read from a catalog file or typed at the menu is validated
before it is stored or printed, and every message names the line it came from.

**Formatting.** Run `clang-format -i` on changed files; `.clang-format` holds the style.

**Writing.** Use plain punctuation in code, comments and documents: no em dashes or en dashes.
`tests/test_headers.cpp` checks this too.
