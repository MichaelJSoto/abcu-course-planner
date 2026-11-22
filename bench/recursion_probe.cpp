// ============================================================================
// recursion_probe.cpp
// Programmer: Michael Soto
// Date: November 22, 2026
// Version: 2.4.2
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
//
// Intent:
//   Test the design alternative the graph code rejected: run a textbook recursive
//   three-color depth-first search on a prerequisite chain of N courses and see whether it
//   finishes or overflows the call stack.
//
// Decision:
//   This program is deliberately allowed to crash. A stack overflow cannot be caught
//   portably, so scripts/run_benchmarks.ps1 runs it as a separate process for each N and
//   records the exit code (0xC00000FD on Windows means stack overflow). The planner itself
//   never uses this code; PrerequisiteGraph searches with an explicit stack instead.
// ============================================================================
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace {

std::vector<std::vector<int>> needs;  // needs[v]: the courses v requires
std::vector<char> color;              // 0 white, 1 gray, 2 black

// The recursive version: one stack frame per course on the current path.
bool hasLoopFrom(int course) {
    color[course] = 1;
    for (const int need : needs[course]) {
        if (color[need] == 1) return true;
        if (color[need] == 0 && hasLoopFrom(need)) return true;
    }
    color[course] = 2;
    return false;
}

}  // namespace

// Builds a single chain of 'length' courses and runs the recursive search from its end.
// scripts/run_benchmarks.ps1 calls it with longer and longer chains to find the length
// where the call stack overflows, which is why the planner's searches use their own stack.
int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::fprintf(stderr, "Usage: recursion_probe <chain length>\n");
        return 2;
    }
    const int length = std::atoi(argv[1]);
    if (length < 1) {
        std::fprintf(stderr, "The chain length must be a positive number.\n");
        return 2;
    }
    needs.assign(static_cast<std::size_t>(length), {});
    for (int i = 1; i < length; ++i) {
        needs[static_cast<std::size_t>(i)].push_back(i - 1);  // course i requires course i - 1
    }
    color.assign(static_cast<std::size_t>(length), 0);
    const bool loop = hasLoopFrom(length - 1);  // start at the end: the deepest path
    std::printf("chain of %d courses: recursive search finished, loop=%s\n", length,
                loop ? "yes" : "no");
    return 0;
}
