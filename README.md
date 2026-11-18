# ABCU Course Planner

A command-line course planner for ABCU's academic advisors, rebuilt for the CS 499 Computer
Science Capstone from my CS 300 Project Two (June 2026). The original program is kept unchanged
in [`original/`](original/).

It loads the Computer Science course catalog from a CSV file into a self-balancing AVL tree,
prints every course in alphanumeric order, and looks up one course with its prerequisites.

## Build and run

See [CONTRIBUTING.md](CONTRIBUTING.md) for the VS Code steps. From a Developer PowerShell:

```
cmake --preset msvc-debug
cmake --build --preset msvc-debug
ctest --preset msvc-debug
build\msvc-debug\abcu_planner.exe
```

Choose option 1 and press Enter to load `abcu_catalog.csv`, option 2 to list every course,
option 3 to look up a course, and option 9 to exit.
