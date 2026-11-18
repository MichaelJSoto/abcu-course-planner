# CS 300 Portfolio: Data Structures and Algorithms

This repository is my portfolio submission for CS 300: DSA Analysis and Design. It collects my work on the ABCU Advising Program, a command-line course planner for academic advisors that I designed and built across two projects. The first project is a written analysis that compares three data structures and recommends one; the second is the working C++ program that implements that recommendation, loading a Computer Science course catalog and printing it in alphanumeric order.

## Repository Contents

| File | Description |
|---|---|
| `ProjectOne-RuntimeAnalysis.md` | Project One: pseudocode and a line-by-line Big O run-time and memory analysis of a vector, a hash table, and a binary search tree, ending in a recommendation. |
| `ProjectTwo.cpp` | Project Two: the working C++ program, an AVL self-balancing binary search tree that loads the catalog and prints the courses in alphanumeric order. |
| `CS 300 ABCU_Advising_Program_Input.csv` | The eight-course input file the program reads. |
| `ProjectOne-RuntimeAnalysis.docx` | The original Word version of the Project One analysis, kept for fidelity. |

## Building and Running

The program is a single C++ file with no external dependencies. To build it with MSVC from a Developer Command Prompt:

```
cl /EHsc /std:c++17 ProjectTwo.cpp
```

You can also open `ProjectTwo.cpp` directly in Visual Studio and build it there. Keep `CS 300 ABCU_Advising_Program_Input.csv` in the same folder as the executable, then run the program and use the menu: choose option 1 and press Enter to load the default file, option 2 to print every course in alphanumeric order, option 3 to look up a single course and its prerequisites, and option 9 to exit.

## Reflection

### What was the problem you were solving in the projects for this course?

The projects asked me to build the advising program ABCU's Computer Science department needed, a command-line tool that an academic advisor could use to work with the course catalog. The program had two jobs. It had to print every course in the catalog in alphanumeric order so an advisor could see the whole program at a glance, and it had to look up any single course the advisor named and print that course's title along with its prerequisites. The data itself arrived as a comma-separated file, one course per line, where each line held a course number, a title, and zero or more prerequisite course numbers. The real problem underneath the two features was a design problem: choosing the data structure that could hold the catalog in memory and serve both of those requests well, because the structure I picked would decide how fast and how cleanly the program could do its work.

### How did you approach the problem? Consider why data structures are important to understand.

I approached it by refusing to commit to a structure before I had evidence. Across the earlier milestones I wrote pseudocode for three candidates, a vector, a hash table, and a binary search tree, and then I analyzed each one with a line-by-line Big O accounting of its run time and memory so I could compare designs I had actually worked through rather than guess. That analysis is what made the decision for me: the binary search tree was the only structure that answered both requirements with one design, because an in-order traversal returns the catalog already sorted in O(n) with no separate sort step, while a single lookup follows one path from the root in O(log n). This is exactly why understanding data structures matters. The logic of loading a file and printing a list barely changes from one structure to the next, but the cost does, and the difference between an O(n) listing and an O(n log n) sort on every request, or between an O(log n) lookup and an O(n) scan, is entirely a consequence of the structure sitting underneath. Knowing how each structure behaves is what let me match the container to the operations the advisors actually perform.

### How did you overcome any roadblocks you encountered while going through the activities or project?

The roadblocks were mostly the quiet kind that only show up once you take the data seriously, and I worked through each one in code. The first was the binary search tree's own weakness: this catalog runs almost in order, from CSCI100 through CSCI400, and a plain tree fed nearly sorted keys degenerates into a linked list and loses the very O(log n) height that made me choose it. I answered that by implementing a self-balancing AVL tree, whose rotations restore balance after each insertion and hold the height at O(log n) regardless of insertion order. The second was that a course can list a prerequisite that is defined on a later line of the file, so I could not validate prerequisites as I read them; I solved that by splitting the work into loadCourses and a separate validatePrerequisites pass that runs only after the whole file is in memory. The third lived in the menu: reading a number straight from the input stream leaves the stream in an error state when a user types a letter, which spins the menu forever, so I read each entry as a whole line with getline and compared it as text instead. A smaller one was Windows line endings leaving a stray carriage return on the last field of every line, which I handled inside the trim helper so it could not corrupt a course number or a lookup.

### How has your work on this project expanded your approach to designing software and developing programs?

This project pushed me toward designing before writing, and toward letting analysis rather than instinct drive the decision. Building three full designs and weighing them against their Big O costs before I wrote the final program was new in how deliberate it was, and it changed the order in which I work: I now want to understand the requirements and the cost of each option first, and only then commit to an implementation I can defend. It also reinforced the value of separating concerns into small functions that each do one thing, such as keeping file loading apart from prerequisite validation, and keeping the parsing helpers apart from the lookup logic, because that separation made the program easier to reason about and easier to change. Designing around the operations the user actually performs, the sorted listing and the single lookup, taught me to let the real use cases shape the structure rather than picking something familiar and forcing the features to fit it.

### How has your work on this project evolved the way you write programs that are maintainable, readable, and adaptable?

My code on this project is noticeably more readable and more maintainable than what I would have written before it, and most of that comes from habits the work made obvious. I commented with intent, explaining why a piece of code exists and not merely what it does, so the reasoning behind the AVL rotations or the after-the-read validation is there for the next reader. I kept the building blocks small and single-purpose, with helpers such as trim, toUpper, and splitOnComma each doing one job, which keeps the parsing and lookup code clean and easy to follow. I also wrote with safety and change in mind: deleting the copy operations under the Rule of Three and freeing every node in the destructor keeps the tree from leaking or double-freeing memory, normalizing input to uppercase makes lookups case-insensitive without scattering special cases through the code, and storing each course's prerequisites in a vector lets one course carry any number of them without altering the rest of the design. Taken together, those choices make the program something I could hand to someone else, or come back to myself months later, and extend without having to relearn it.
