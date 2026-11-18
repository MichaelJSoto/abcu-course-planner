# Project One: Pseudocode and Runtime Analysis

**Author:** Michael Soto  
**Course:** CS-300 DSA: Analysis and Design  
**Instructor:** Professor Nathan Lebel  
**Date:** June 14, 2026

## Design Summary

This document consolidates the three designs I built across the previous milestones and finishes the work ABCU's advising team asked for. The program does two jobs for an advisor: print every Computer Science course in alphanumeric order, and, for any single course the advisor names, print that course's title along with its prerequisites. Rather than commit to one container up front, I give pseudocode for all three structures I explored earlier (a vector, a hash table, and a binary search tree), so the runtime analysis compares designs I have actually worked through. All three store the same Course object: a course number, a title, and a vector of prerequisite course numbers; keeping the prerequisites in that inner vector lets one Course carry none, one, or several without changing the rest of the design. Two decisions run through every version. File handling is split into loadCourses and validatePrerequisites, because a course can name a prerequisite defined on a later line, so prerequisites can only be checked after the whole file has been read. And all three answer to one menu, so the advisor drives the program the same way no matter which container sits underneath.

## Pseudocode

The shared Course object and the menu are shown once. The file, search, and print routines are then given for each data structure in turn, since the rubric asks that the work for the vector, hash table, and tree all be resubmitted and brought up to date. Each loadCourses reads and parses the file the same way; what changed from one structure to the next is the single line that stores a course and the validatePrerequisites routine that confirms every prerequisite is real.

### Course object (shared)

```
Course:
    courseNumber  : string
    name          : string
    prerequisites : vector of string
```

### Menu and program flow (shared by all three structures)

```
displayMenu():
    print "ABCU Advising Program"
    print "  1. Load Data Structure"
    print "  2. Print Course List"
    print "  3. Print Course"
    print "  9. Exit"
    print "What would you like to do? "

main():
    structure <- empty data structure    # a vector, hash table, or tree
    loaded <- false                       # blocks options 2 and 3 until loaded
    choice <- 0
    while choice != 9:
        displayMenu()
        choice <- read integer from user
        if choice == 1:
            if loadCourses("courses.csv", structure):
                loaded <- true
                print "Courses loaded."
            else:
                print "The file could not be loaded. Check it and try again."
        else if choice == 2 and loaded:
            printAllCourses(structure)    # prints in alphanumeric order
        else if choice == 3 and loaded:
            print "Enter a course number: "
            userInput <- trim(read line from user)
            searchCourse(structure, userInput)
        else if (choice == 2 or choice == 3) and not loaded:
            print "Please load the data first by choosing option 1."
        else if choice == 9:
            print "Goodbye."
        else:
            print choice + " is not a valid option."
```

### Vector

```
loadCourses(fileName, courses) -> bool:
    if file fileName cannot be opened:
        print "Error: could not open file " + fileName
        return false
    lineNumber <- 0
    while not at end of file:
        line <- next line from file
        lineNumber <- lineNumber + 1
        if line is empty:
            continue
        tokens <- split line on ","
        if length of tokens < 2:          # need at least a number and a title
            print "Error on line " + lineNumber + ": fewer than 2 values"
            continue
        course <- new Course
        course.courseNumber <- trim(tokens[0])
        course.name <- trim(tokens[1])
        for i from 2 to length of tokens - 1:    # remaining tokens are prerequisites
            append trim(tokens[i]) to course.prerequisites
        append course to courses          # store at the end of the list
    close file
    return validatePrerequisites(courses) # all prerequisites must be real

validatePrerequisites(courses) -> bool:
    allValid <- true
    for i from 0 to length of courses - 1:
        for each prereq in courses[i].prerequisites:
            found <- false
            for k from 0 to length of courses - 1:    # linear search of the whole list
                if courses[k].courseNumber == prereq:
                    found <- true
                    break
            if not found:
                print "Error: prerequisite " + prereq + " for "
                    + courses[i].courseNumber + " is not a course in the file"
                allValid <- false
    return allValid

searchCourse(courses, courseNumber):
    for i from 0 to length of courses - 1:    # scan until the match is found
        if courses[i].courseNumber == courseNumber:
            print courses[i].courseNumber + ", " + courses[i].name
            if courses[i].prerequisites is empty:
                print "Prerequisites: none"
            else:
                print "Prerequisites:"
                for each prereq in courses[i].prerequisites:
                    for k from 0 to length of courses - 1:
                        if courses[k].courseNumber == prereq:
                            print "  " + courses[k].courseNumber + ", " + courses[k].name
                            break
            return
    print "Course " + courseNumber + " was not found"

printAllCourses(courses):    # Option 2 - alphanumeric order
    sortedList <- copy of courses
    sort sortedList by courseNumber ascending    # comparison sort, O(n log n)
    for each course in sortedList:
        print course.courseNumber + ", " + course.name
```

### Hash Table

```
HashTable:
    tableSize : integer constant      # a prime, e.g. 17
    buckets   : array[tableSize] of (vector of Course)

hash(key, tableSize) -> integer:
    hashValue <- 0
    for each character ch in key:
        hashValue <- (hashValue * 31 + asciiValue(ch)) mod tableSize
    return hashValue

insert(table, course):
    index <- hash(course.courseNumber, table.tableSize)
    append course to table.buckets[index]    # collisions chain in the bucket

getCourse(table, courseNumber) -> Course or NOT_FOUND:
    index <- hash(courseNumber, table.tableSize)
    for each course in table.buckets[index]:    # search one short bucket only
        if course.courseNumber == courseNumber:
            return course
    return NOT_FOUND

loadCourses(fileName, table) -> bool:
    if file fileName cannot be opened:
        print "Error: could not open file " + fileName
        return false
    lineNumber <- 0
    while not at end of file:
        line <- next line from file
        lineNumber <- lineNumber + 1
        if line is empty:
            continue
        tokens <- split line on ","
        if length of tokens < 2:          # need at least a number and a title
            print "Error on line " + lineNumber + ": fewer than 2 values"
            continue
        course <- new Course
        course.courseNumber <- trim(tokens[0])
        course.name <- trim(tokens[1])
        for i from 2 to length of tokens - 1:    # remaining tokens are prerequisites
            append trim(tokens[i]) to course.prerequisites
        insert(table, course)             # hash on courseNumber, then store
    close file
    return validatePrerequisites(table)   # all prerequisites must be real

validatePrerequisites(table) -> bool:
    allValid <- true
    for each bucket in table.buckets:
        for each course in bucket:
            for each prereq in course.prerequisites:
                if getCourse(table, prereq) == NOT_FOUND:    # direct lookup, average O(1)
                    print "Error: prerequisite " + prereq + " for "
                        + course.courseNumber + " is not a course in the file"
                    allValid <- false
    return allValid

searchCourse(table, courseNumber):
    course <- getCourse(table, courseNumber)    # average O(1)
    if course == NOT_FOUND:
        print "Course " + courseNumber + " was not found"
        return
    print course.courseNumber + ", " + course.name
    if course.prerequisites is empty:
        print "Prerequisites: none"
    else:
        print "Prerequisites:"
        for each prereq in course.prerequisites:
            prereqCourse <- getCourse(table, prereq)    # direct lookup
            if prereqCourse != NOT_FOUND:
                print "  " + prereqCourse.courseNumber + ", " + prereqCourse.name

printAllCourses(table):    # Option 2 - alphanumeric order
    sortedList <- empty vector of Course
    for each bucket in table.buckets:    # gather all, O(n + tableSize)
        for each course in bucket:
            append course to sortedList
    sort sortedList by courseNumber ascending    # unordered, so sort: O(n log n)
    for each course in sortedList:
        print course.courseNumber + ", " + course.name
```

### Binary Search Tree

```
Node:
    course : Course
    left   : Node pointer    # smaller course numbers
    right  : Node pointer    # larger course numbers

BinarySearchTree:
    root : Node pointer      # null when the tree is empty

insert(tree, course):
    tree.root <- insertNode(tree.root, course)

insertNode(node, course) -> Node:
    if node is null:                  # found the empty spot
        return new Node(course)
    if course.courseNumber < node.course.courseNumber:
        node.left <- insertNode(node.left, course)     # smaller, go left
    else:
        node.right <- insertNode(node.right, course)   # otherwise go right
    return node

getCourse(tree, courseNumber) -> Course or NOT_FOUND:
    current <- tree.root
    while current is not null:
        if courseNumber == current.course.courseNumber:
            return current.course
        else if courseNumber < current.course.courseNumber:
            current <- current.left     # target is smaller, go left
        else:
            current <- current.right    # target is larger, go right
    return NOT_FOUND

loadCourses(fileName, tree) -> bool:
    if file fileName cannot be opened:
        print "Error: could not open file " + fileName
        return false
    lineNumber <- 0
    while not at end of file:
        line <- next line from file
        lineNumber <- lineNumber + 1
        if line is empty:
            continue
        tokens <- split line on ","
        if length of tokens < 2:          # need at least a number and a title
            print "Error on line " + lineNumber + ": fewer than 2 values"
            continue
        course <- new Course
        course.courseNumber <- trim(tokens[0])
        course.name <- trim(tokens[1])
        for i from 2 to length of tokens - 1:    # remaining tokens are prerequisites
            append trim(tokens[i]) to course.prerequisites
        insert(tree, course)              # place the node by courseNumber
    close file
    return validatePrerequisites(tree)    # all prerequisites must be real

validatePrerequisites(tree) -> bool:
    return validateNode(tree.root, tree)

validateNode(node, tree) -> bool:
    if node is null:
        return true
    valid <- true
    for each prereq in node.course.prerequisites:
        if getCourse(tree, prereq) == NOT_FOUND:    # average O(log n) lookup
            print "Error: prerequisite " + prereq + " for "
                + node.course.courseNumber + " is not a course in the file"
            valid <- false
    if not validateNode(node.left, tree):    # check the left subtree
        valid <- false
    if not validateNode(node.right, tree):   # and the right subtree
        valid <- false
    return valid

searchCourse(tree, courseNumber):
    course <- getCourse(tree, courseNumber)    # average O(log n)
    if course == NOT_FOUND:
        print "Course " + courseNumber + " was not found"
        return
    print course.courseNumber + ", " + course.name
    if course.prerequisites is empty:
        print "Prerequisites: none"
    else:
        print "Prerequisites:"
        for each prereq in course.prerequisites:
            prereqCourse <- getCourse(tree, prereq)    # direct lookup in the tree
            if prereqCourse != NOT_FOUND:
                print "  " + prereqCourse.courseNumber + ", " + prereqCourse.name

printAllCourses(tree):    # Option 2 - alphanumeric order
    printInOrder(tree.root)

printInOrder(node):
    if node is null:
        return
    printInOrder(node.left)     # smaller course numbers first
    print node.course.courseNumber + ", " + node.course.name
    printInOrder(node.right)    # larger course numbers last
```

## Runtime Analysis

The rubric asks for the worst-case running time of reading the file and creating the course objects (the loadCourses routine) for each structure; the menu and the print functions are left out of this part. Following the Pseudocode Document, every line costs 1 unless it calls another function, in which case its cost is that function's running time, and each line is multiplied by the number of times it runs for n courses. Because the three loadCourses routines share the same reading-and-parsing steps, the tables are identical except for two rows (the line that stores each course and the validatePrerequisites call), so that is where the structure parts ways.

### Vector: loadCourses

| Code | Line Cost | # Times Executes | Total Cost |
|---|---|---|---|
| open file; if it cannot open, return false | 1 | 1 | 1 |
| lineNumber <- 0 | 1 | 1 | 1 |
| while not at end of file | 1 | n + 1 | n + 1 |
| read line; split on commas into tokens | 1 | n | n |
| skip blank or malformed lines | 1 | n | n |
| create Course; set number and name | 1 | n | n |
| copy prerequisites into the course | 1 | n | n |
| append course to the vector | 1 | n | n |
| close file | 1 | 1 | 1 |
| return validatePrerequisites(courses) | n² | 1 | n² |

*Total cost: n² + 6n + 4, which is O(n²).*

validatePrerequisites dominates: for each of the n courses it linearly scans all n to confirm each prerequisite, so the routine is O(n²); the read-and-build loop on its own is only O(n). There is no faster case here, because the nested scan always runs to a completion.

### Hash Table: loadCourses

| Code | Line Cost | # Times Executes | Total Cost |
|---|---|---|---|
| open file; if it cannot open, return false | 1 | 1 | 1 |
| lineNumber <- 0 | 1 | 1 | 1 |
| while not at end of file | 1 | n + 1 | n + 1 |
| read line; split on commas into tokens | 1 | n | n |
| skip blank or malformed lines | 1 | n | n |
| create Course; set number and name | 1 | n | n |
| copy prerequisites into the course | 1 | n | n |
| insert course (hash number, append to bucket) | 1 | n | n |
| close file | 1 | 1 | 1 |
| return validatePrerequisites(table) | n | 1 | n |

*Total cost: 7n + 4, which is O(n) expected; worst case O(n²).*

Worst case: if every course number hashed to the same bucket, validatePrerequisites would slow to O(n²). A prime table size larger than n keeps the buckets short, so the expected build cost is O(n).

### Binary Search Tree: loadCourses

| Code | Line Cost | # Times Executes | Total Cost |
|---|---|---|---|
| open file; if it cannot open, return false | 1 | 1 | 1 |
| lineNumber <- 0 | 1 | 1 | 1 |
| while not at end of file | 1 | n + 1 | n + 1 |
| read line; split on commas into tokens | 1 | n | n |
| skip blank or malformed lines | 1 | n | n |
| create Course; set number and name | 1 | n | n |
| copy prerequisites into the course | 1 | n | n |
| insert course (descend tree by number) | log n | n | n log n |
| close file | 1 | 1 | 1 |
| return validatePrerequisites(tree) | n log n | 1 | n log n |

*Total cost: 2n log n + 5n + 4, which is O(n log n) expected; worst case O(n²).*

Worst case: courses inserted in already-sorted order (which this catalog nearly is, running CSCI100 through CSCI400) unbalance the tree into a chain and push the build to O(n²). A self-balancing tree holds it at O(n log n).

### Operations compared

Pulling the operations together shows why no single structure dominates. The table below adds the two operations the advisors actually use, looking up one course and printing the sorted list, alongside the build cost and memory, since the recommendation must weigh all four, not just the cost of loading the file.

| Operation | Vector | Hash Table | Binary Search Tree |
|---|---|---|---|
| Build from file (loadCourses, incl. validation) | O(n²) | O(n) expected | O(n log n) expected |
| Look up one course (Option 3) | O(n) | O(1) expected | O(log n) expected |
| Print sorted list (Option 2) | O(n log n) | O(n log n) | O(n) |
| Memory | O(n), contiguous | O(n) + empty buckets | O(n) + 2 pointers / node |

Expected costs assume a well-distributed hash and a balanced tree; as the tables show, both degrade to an O(n²) build in the worst case. All three hold the n courses in O(n) space, so memory separates them only by constant overhead: the vector is leanest, packing courses into contiguous cells; the hash table trades memory for speed, keeping a table larger than n so some buckets stay empty; and the tree spends two child pointers on every node. For eight courses these gaps are a rounding error, meaningful only as a guide to how each design scales.

## Advantages and Disadvantages

The vector is the simplest structure to write and reason about, and its contiguous memory makes it the most compact and cache-friendly of the three; appending a course during loading costs only O(1). But it serves neither requirement well. A lookup scans the list at an O(n), and because the courses sit in the order they were read, printing the sorted list means sorting a copy at O(n log n) every time the advisor asks for it. For eight courses this is invisible, but the vector does the least to earn its keep as the catalog grows.

The hash table is built for exactly one of the two requirements. Its average O(1) lookup is the fastest way to answer, "what are the prerequisites for this course," and loading the file is a clean O(n). Its weakness is the other requirement: a hash table scatters its entries by hash value, so it has no natural order at all. Producing the alphanumeric list, the advisors' first and most visible task, forces it to gather every entry and sort them at O(n log n) on each request. Collisions can also drag lookups toward O(n), and the oversized bucket array spends some memory on empty slots.

The binary search tree is the only structure that answers both requirements with one design. A lookup follows a single path from the root at an average of O(log n) (slower than the hash table but far better than the vector), and an in-order traversal walks the courses out already sorted in O(n) with no separate sort, which is precisely the listing the advisors want. Its honest costs are two child pointers per node and a real risk of imbalance: if courses arrive in sorted order, the tree degenerates into a list and its operations slip toward O(n). That risk is well understood and is removed by a self-balancing tree such as an AVL or red-black tree, which guarantees O(log n) height while preserving the cheap in-order listing.

## Recommendation

I recommend the binary search tree for the coding project, and the decision falls out of the two requirements read against the Big O results. The advisors' first and most visible task is printing the whole catalog in alphanumeric order, and only the tree produces that listing for free: an in-order traversal returns the courses already sorted in O(n), while both the vector and the hash table must run an O(n log n) sort every time the list is requested, and the hash table cannot put its data in order on its own at all. Looking up a single course, the tree handles in an average O(log n): slower than the hash table's O(1) but far better than the vector's O(n), and more than quick enough for a catalog this size. The hash table therefore wins only the one lookup it was designed for while losing the headline requirement, and the vector is the easiest to write but the weakest fit once the list must be sorted. The tree's one real weakness, imbalance from the near-sorted insertion this catalog invites (CSCI100 through CSCI400), I would answer in code with a self-balancing tree such as an AVL or a red-black tree, which guarantees O(log n) height regardless of insertion order while keeping the cheap in-order listing. With only eight courses today the practical gap is negligible, so the deciding factor is design fit: the binary search tree is the one structure that satisfies both the advisors' requirements cleanly and still scales, and that is why it is the right foundation for Project Two.
