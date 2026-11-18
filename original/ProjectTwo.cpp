//============================================================================
// Name        : ProjectTwo.cpp
// Author      : Michael Soto
// Course      : CS-300 DSA: Analysis and Design
// Instructor  : Professor Nathan Lebel
// Date        : June 21, 2026
// Description : ABCU Advising Program (Project Two). A command-line course
//               planner for academic advisors. The program loads a Computer
//               Science course catalog from a CSV file into a self-balancing
//               (AVL) binary search tree, then lets an advisor:
//                 1. Load the data structure from a file
//                 2. Print every course in alphanumeric order
//                 3. Print a single course's title and its prerequisites
//                 9. Exit
//
//               The binary search tree was the data structure recommended in
//               Project One: an in-order traversal returns the catalog already
//               sorted in O(n), and a balanced (AVL) tree guarantees O(log n)
//               height so lookups stay fast regardless of insertion order.
//
//               Runtime (n = number of courses), matching the Project One
//               analysis:
//                 - Load file + validate prerequisites : O(n log n) expected
//                 - Look up one course (option 3)       : O(log n)
//                 - Print sorted list (option 2)        : O(n) in-order walk
//                 - Memory                              : O(n)
//============================================================================

#include <iostream>   // std::cout, std::cin
#include <fstream>    // std::ifstream (reading the CSV file)
#include <sstream>    // std::stringstream (splitting a line into fields)
#include <string>     // std::string, std::getline
#include <vector>     // std::vector (prerequisite lists and traversal results)
#include <algorithm>  // std::max, std::transform
#include <cctype>     // std::toupper

//============================================================================
// Course: the single data record stored in the tree.
//   - courseNumber : the unique key, e.g. "CSCI300" (also the sort key)
//   - name         : the human-readable title, e.g. "Introduction to Algorithms"
//   - prerequisites : zero, one, or more course numbers this course requires
//
// Keeping the prerequisites in an inner vector lets one Course carry any number
// of prerequisites without changing the rest of the design.
//============================================================================
struct Course {
    std::string courseNumber;
    std::string name;
    std::vector<std::string> prerequisites;
};

//============================================================================
// String helper functions
//
// These are small, single-purpose utilities used while parsing the file and
// normalizing user input. Keeping them separate keeps the parsing and lookup
// code readable.
//============================================================================

// Remove leading and trailing whitespace. The " \t\r\n" set includes the
// carriage return '\r' so Windows-style line endings (\r\n) do not leave a
// stray character on the end of the last field on each line.
std::string trim(const std::string& text) {
    const std::string whitespace = " \t\r\n";
    const std::size_t start = text.find_first_not_of(whitespace);
    if (start == std::string::npos) {
        return "";  // the string is empty or all whitespace
    }
    const std::size_t end = text.find_last_not_of(whitespace);
    return text.substr(start, end - start + 1);
}

// Return an uppercase copy of the text. Course numbers in the catalog are
// uppercase (e.g. "CSCI400"), so normalizing both stored keys and user input
// to uppercase makes lookups case-insensitive ("csci400" still finds CSCI400).
std::string toUpper(const std::string& text) {
    std::string result = text;
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
    return result;
}

// Split a single CSV line into its comma-separated fields. A trailing empty
// field (from a line ending in a comma, such as "CSCI350,Operating Systems,")
// is naturally dropped by getline, and any remaining empty fields are filtered
// out by the caller when building the prerequisite list.
std::vector<std::string> splitOnComma(const std::string& line) {
    std::vector<std::string> tokens;
    std::stringstream lineStream(line);
    std::string token;
    while (std::getline(lineStream, token, ',')) {
        tokens.push_back(token);
    }
    return tokens;
}

//============================================================================
// CourseBST: a self-balancing (AVL) binary search tree of Course records,
// keyed and ordered by courseNumber.
//
// Why AVL: a plain BST can degenerate into a linked list when items are
// inserted in (near) sorted order, which would slow lookups to O(n). The AVL
// tree keeps itself balanced after every insertion using rotations, so its
// height stays O(log n) and lookups stay fast. Because rotations preserve the
// binary-search ordering, an in-order traversal still prints the courses in
// sorted order.
//============================================================================
class CourseBST {
public:
    CourseBST() : root(nullptr) {}

    // Destructor frees every node so the program leaves no memory leaks (RAII).
    ~CourseBST() { destroy(root); }

    // This class owns raw pointers, so copying it would risk a double free.
    // Deleting the copy operations (Rule of Three) makes that a compile error
    // instead of a subtle runtime bug.
    CourseBST(const CourseBST&) = delete;
    CourseBST& operator=(const CourseBST&) = delete;

    // Insert a course, keeping the tree balanced.
    void insert(const Course& course) {
        root = insertNode(root, course);
    }

    // Find a course by number. Returns a pointer to the stored Course, or
    // nullptr if it is not in the tree.
    const Course* find(const std::string& courseNumber) const {
        Node* current = root;
        while (current != nullptr) {
            if (courseNumber == current->course.courseNumber) {
                return &current->course;
            } else if (courseNumber < current->course.courseNumber) {
                current = current->left;   // target is smaller, go left
            } else {
                current = current->right;  // target is larger, go right
            }
        }
        return nullptr;  // not found
    }

    // Print every course to the console in alphanumeric order. The in-order
    // traversal visits left subtree, node, then right subtree, which yields
    // ascending courseNumber order in O(n) with no separate sort step.
    void printInOrder() const {
        printInOrder(root);
    }

    // Return pointers to every course in sorted order. Used to count courses
    // and to validate prerequisites without exposing the tree's internals.
    std::vector<const Course*> getAllCourses() const {
        std::vector<const Course*> courses;
        collect(root, courses);
        return courses;
    }

    // Remove all nodes so the structure can be reloaded from a file cleanly.
    void clear() {
        destroy(root);
        root = nullptr;
    }

private:
    // A tree node owns its course and its two children. 'height' is the height
    // of the subtree rooted here and is what the AVL balancing logic relies on.
    struct Node {
        Course course;
        Node* left;
        Node* right;
        int height;
        explicit Node(const Course& c)
            : course(c), left(nullptr), right(nullptr), height(1) {}
    };

    Node* root;

    // Height of a node (0 for an empty/null subtree).
    int height(Node* node) const {
        return node == nullptr ? 0 : node->height;
    }

    // Balance factor = left height - right height. The AVL invariant keeps this
    // in the range [-1, 1] for every node; a value outside that range triggers
    // a rotation.
    int balanceFactor(Node* node) const {
        return node == nullptr ? 0 : height(node->left) - height(node->right);
    }

    // Recompute a node's height from its children after a change.
    void updateHeight(Node* node) {
        node->height = 1 + std::max(height(node->left), height(node->right));
    }

    // Right rotation around y (fixes a left-heavy subtree). Returns the new
    // root of the rotated subtree.
    //        y               x
    //       / \             / \
    //      x   T3   -->    T1  y
    //     / \                 / \
    //    T1  T2             T2  T3
    Node* rotateRight(Node* y) {
        Node* x = y->left;
        Node* T2 = x->right;
        x->right = y;
        y->left = T2;
        updateHeight(y);  // y is now lower, update it first
        updateHeight(x);
        return x;
    }

    // Left rotation around x (fixes a right-heavy subtree). Mirror of the above.
    Node* rotateLeft(Node* x) {
        Node* y = x->right;
        Node* T2 = y->left;
        y->left = x;
        x->right = T2;
        updateHeight(x);
        updateHeight(y);
        return y;
    }

    // Recursively insert a course, then rebalance on the way back up.
    Node* insertNode(Node* node, const Course& course) {
        // 1. Standard BST insertion.
        if (node == nullptr) {
            return new Node(course);
        }
        if (course.courseNumber < node->course.courseNumber) {
            node->left = insertNode(node->left, course);
        } else if (course.courseNumber > node->course.courseNumber) {
            node->right = insertNode(node->right, course);
        } else {
            return node;  // duplicate course number: keep the existing entry
        }

        // 2. Update this ancestor's height now that a descendant was added.
        updateHeight(node);

        // 3. Rebalance if this node is now unbalanced. There are four cases,
        //    decided by the balance factor and which side the new key went.
        const int balance = balanceFactor(node);

        // Left-Left: new key is in the left child's left subtree.
        if (balance > 1 && course.courseNumber < node->left->course.courseNumber) {
            return rotateRight(node);
        }
        // Right-Right: new key is in the right child's right subtree.
        if (balance < -1 && course.courseNumber > node->right->course.courseNumber) {
            return rotateLeft(node);
        }
        // Left-Right: new key is in the left child's right subtree.
        if (balance > 1 && course.courseNumber > node->left->course.courseNumber) {
            node->left = rotateLeft(node->left);
            return rotateRight(node);
        }
        // Right-Left: new key is in the right child's left subtree.
        if (balance < -1 && course.courseNumber < node->right->course.courseNumber) {
            node->right = rotateRight(node->right);
            return rotateLeft(node);
        }

        return node;  // already balanced
    }

    // In-order traversal that prints "courseNumber, name" for each course.
    void printInOrder(Node* node) const {
        if (node == nullptr) {
            return;
        }
        printInOrder(node->left);
        std::cout << node->course.courseNumber << ", " << node->course.name << "\n";
        printInOrder(node->right);
    }

    // In-order traversal that appends each course pointer to 'out' (sorted).
    void collect(Node* node, std::vector<const Course*>& out) const {
        if (node == nullptr) {
            return;
        }
        collect(node->left, out);
        out.push_back(&node->course);
        collect(node->right, out);
    }

    // Post-order traversal that deletes every node (children before parent).
    void destroy(Node* node) {
        if (node == nullptr) {
            return;
        }
        destroy(node->left);
        destroy(node->right);
        delete node;
    }
};

//============================================================================
// validatePrerequisites: confirm every prerequisite names a course that is
// actually in the catalog. This runs after the whole file has been read,
// because a course may list a prerequisite that is defined on a later line.
// Returns true only if all prerequisites are valid.
//============================================================================
bool validatePrerequisites(const CourseBST& courses) {
    bool allValid = true;
    const std::vector<const Course*> allCourses = courses.getAllCourses();
    for (const Course* course : allCourses) {
        for (const std::string& prereq : course->prerequisites) {
            if (courses.find(prereq) == nullptr) {
                std::cout << "Error: prerequisite " << prereq << " for "
                          << course->courseNumber
                          << " is not a course in the file.\n";
                allValid = false;
            }
        }
    }
    return allValid;
}

//============================================================================
// loadCourses: open the CSV file and load each course into the tree.
//
// File format (comma-separated, one course per line):
//   courseNumber,name,prerequisite1,prerequisite2,...
// The course number and name are always present; there may be zero or more
// prerequisites. Returns true if the file opened and all prerequisites are
// valid; false otherwise.
//============================================================================
bool loadCourses(const std::string& fileName, CourseBST& courses) {
    std::ifstream file(fileName);
    if (!file.is_open()) {
        std::cout << "Error: could not open file " << fileName << ".\n";
        return false;
    }

    // Start from an empty tree so re-loading does not stack duplicate courses.
    courses.clear();

    std::string line;
    int lineNumber = 0;
    while (std::getline(file, line)) {
        ++lineNumber;

        // Skip blank lines (including lines that are only whitespace).
        if (trim(line).empty()) {
            continue;
        }

        // A valid line needs at least a course number and a title.
        std::vector<std::string> tokens = splitOnComma(line);
        if (tokens.size() < 2) {
            std::cout << "Warning: line " << lineNumber
                      << " has fewer than two values and was skipped.\n";
            continue;
        }

        // Build the course. Course number and title are the first two fields.
        Course course;
        course.courseNumber = toUpper(trim(tokens[0]));
        course.name = trim(tokens[1]);

        // Any remaining fields are prerequisites. Empty fields (from trailing
        // commas like "MATH201,Discrete Mathematics,,") are filtered out so
        // they do not become blank prerequisites.
        for (std::size_t i = 2; i < tokens.size(); ++i) {
            const std::string prereq = toUpper(trim(tokens[i]));
            if (!prereq.empty()) {
                course.prerequisites.push_back(prereq);
            }
        }

        courses.insert(course);
    }
    file.close();

    // Loading succeeds only if every prerequisite refers to a real course.
    return validatePrerequisites(courses);
}

//============================================================================
// User-interface functions
//============================================================================

// Print the menu exactly as shown in the Project Two sample output.
void displayMenu() {
    std::cout << "\n"
              << "   1. Load Data Structure.\n"
              << "   2. Print Course List.\n"
              << "   3. Print Course.\n"
              << "   9. Exit\n"
              << "\n"
              << "What would you like to do? ";
}

// Option 2: print the whole catalog in alphanumeric order.
//
// The in-order traversal of the BST visits left subtree -> node -> right
// subtree, so courses come out sorted by courseNumber from lowest to highest
// (as the directions require) with no separate sort step. This prints CSCI300
// before CSCI301 -- true alphanumeric order. The SNHU sample output happens to
// list CSCI301 before CSCI300, which is not alphanumeric; this program follows
// the written "lowest to highest" instruction rather than reproduce that.
void printCourseList(const CourseBST& courses) {
    std::cout << "Here is a sample schedule:\n\n";
    courses.printInOrder();
}

// Option 3: print one course's title and its prerequisites (number and title).
// The lookup is case-insensitive because the input is normalized to uppercase.
void printCourse(const CourseBST& courses, const std::string& rawInput) {
    const std::string courseNumber = toUpper(trim(rawInput));
    const Course* course = courses.find(courseNumber);

    if (course == nullptr) {
        std::cout << "Course " << courseNumber << " was not found.\n";
        return;
    }

    // First line: the course itself.
    std::cout << course->courseNumber << ", " << course->name << "\n";

    // Then its prerequisites. The directions ask for the prerequisite course
    // "numbers and titles," so each prerequisite is printed with both its number
    // and its title (the SNHU sample shows numbers only). Listing one per line
    // keeps each number+title pair readable.
    if (course->prerequisites.empty()) {
        std::cout << "Prerequisites: none\n";
        return;
    }

    std::cout << "Prerequisites:\n";
    for (const std::string& prereq : course->prerequisites) {
        const Course* prereqCourse = courses.find(prereq);
        if (prereqCourse != nullptr) {
            std::cout << "  " << prereqCourse->courseNumber << ", "
                      << prereqCourse->name << "\n";
        } else {
            // Should not happen after validation, but print the number alone
            // rather than nothing if a title is somehow unavailable.
            std::cout << "  " << prereq << "\n";
        }
    }
}

//============================================================================
// main: drive the menu loop.
//
// User input is read a whole line at a time with getline and then compared as
// text. This avoids the classic "cin >> int" failure state, where typing a
// letter leaves the stream in an error mode and spins the menu forever. Any
// unrecognized entry simply reports an invalid option.
//============================================================================
int main() {
    CourseBST courses;                 // the advising catalog
    bool loaded = false;               // blocks options 2 and 3 until loaded
    const std::string defaultFile = "CS 300 ABCU_Advising_Program_Input.csv";

    std::cout << "Welcome to the course planner.\n";

    std::string input;
    while (true) {
        displayMenu();

        // Stop cleanly if input ends (e.g. piped input is exhausted).
        if (!std::getline(std::cin, input)) {
            break;
        }
        const std::string choice = trim(input);

        if (choice == "1") {
            // Prompt for the file name; pressing Enter uses the default file.
            std::cout << "Enter the file name to load (press Enter for \""
                      << defaultFile << "\"): ";
            std::string fileName;
            std::getline(std::cin, fileName);
            fileName = trim(fileName);
            if (fileName.empty()) {
                fileName = defaultFile;
            }

            if (loadCourses(fileName, courses)) {
                loaded = true;
                const std::size_t count = courses.getAllCourses().size();
                std::cout << "Courses loaded successfully. " << count
                          << (count == 1 ? " course" : " courses") << " read.\n";
            } else {
                loaded = false;
                std::cout << "The data could not be loaded. "
                          << "Please check the file and try again.\n";
            }
        } else if (choice == "2") {
            if (loaded) {
                printCourseList(courses);
            } else {
                std::cout << "Please load the data first by choosing option 1.\n";
            }
        } else if (choice == "3") {
            if (loaded) {
                std::cout << "What course do you want to know about? ";
                std::string courseInput;
                std::getline(std::cin, courseInput);
                printCourse(courses, courseInput);
            } else {
                std::cout << "Please load the data first by choosing option 1.\n";
            }
        } else if (choice == "9") {
            std::cout << "Thank you for using the course planner!\n";
            break;
        } else {
            // Matches the sample's "8 is not a valid option." message.
            std::cout << choice << " is not a valid option.\n";
        }
    }

    return 0;
}
