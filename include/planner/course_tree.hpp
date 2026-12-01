// ============================================================================
// course_tree.hpp
// Programmer: Michael Soto
// Date: December 1, 2026
// Version: 2.4.3
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
// Origin: the CourseBST class in ProjectTwo.cpp (CS 300 Project Two, June 2026).
//
// Intent:
//   Store the catalog in a self-balancing (AVL) binary search tree keyed by course number,
//   so a lookup is O(log n) and an in-order walk lists the courses already sorted in O(n).
//
// Decision:
//   The CS 300 tree managed nodes with raw new and delete and guarded against copies by
//   hand (code review finding A11). Each node now owns its children through
//   std::unique_ptr, so a leak or a double free cannot be written by mistake, and the tree
//   can be moved cheaply but never copied. The tree also keeps a running count, so size()
//   is O(1); CS 300 copied a pointer to every course into a new vector just to count them
//   (finding A3). Rebalancing now reads the child's balance factor instead of comparing
//   keys, which gives the same four rotations and does not depend on which key was inserted.
// ============================================================================
#pragma once

#include <cstddef>
#include <memory>
#include <string_view>
#include <utility>
#include <vector>

#include "planner/course.hpp"

namespace planner {

/// A self-balancing (AVL) binary search tree of courses, ordered by course number.
///
/// Why AVL (the CS 300 reasoning, still true): a plain binary search tree degenerates into a
/// linked list when keys arrive in near-sorted order, as this catalog's do, and lookups slow
/// to O(n). Rotations after each insertion keep the height O(log n), and because rotations
/// preserve the search order, an in-order walk still visits courses in sorted order.
class CourseTree {
public:
    CourseTree() = default;
    ~CourseTree() = default;  // unique_ptr children free every node (RAII)

    // Moving hands over the nodes in O(1); copying is not needed anywhere, so it is not allowed.
    CourseTree(CourseTree&&) noexcept = default;
    CourseTree& operator=(CourseTree&&) noexcept = default;
    CourseTree(const CourseTree&) = delete;
    CourseTree& operator=(const CourseTree&) = delete;

    /// Inserts a course in O(log n), rebalancing on the way back up.
    ///
    /// Returns the stored course with that number and true when it was added. When the number
    /// is already present, nothing changes and the result is the existing course and false,
    /// so the caller can report the duplicate with both line numbers.
    std::pair<const Course*, bool> insert(Course course);

    /// Finds a course by its exact (already uppercase) number in O(log n); nullptr if absent.
    const Course* find(std::string_view number) const;

    /// Number of courses, kept as a running count: O(1).
    std::size_t size() const noexcept { return size_; }

    /// True when the tree holds no courses.
    bool empty() const noexcept { return size_ == 0; }

    /// Height of the tree in nodes (0 when empty). AVL keeps this below 1.4405 log2(n + 2).
    int height() const noexcept;

    /// Calls visit(course) for every course in ascending course-number order: O(n).
    template <typename Visit>
    void forEachInOrder(Visit&& visit) const {
        visitInOrder(root_.get(), visit);
    }

    /// Pointers to every course in sorted order: O(n) time and O(n) extra memory.
    std::vector<const Course*> inOrder() const;

    /// Checks every AVL rule: search order, stored heights, balance factors in [-1, 1], and
    /// the running count. O(n). Used by the tests after every insertion.
    bool checkInvariants() const;

private:
    // A node owns its course and its two subtrees. 'height' is the height of the subtree
    // rooted here; the balancing logic relies on it.
    struct Node {
        // A new node is a leaf, so it starts with no children and a height of 1.
        explicit Node(Course c) : course(std::move(c)) {}
        Course course;
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;
        int height = 1;
    };

    // Recursive in-order walk: left subtree, this node, right subtree. Recursion is safe
    // here because AVL keeps the height below 1.4405 log2(n + 2), under 25 levels even at
    // 100,000 courses.
    template <typename Visit>
    static void visitInOrder(const Node* node, Visit& visit) {
        if (node == nullptr) {
            return;
        }
        visitInOrder(node->left.get(), visit);   // smaller numbers first
        visit(node->course);                     // then this course
        visitInOrder(node->right.get(), visit);  // then larger numbers
    }

    // Height of a subtree, where an empty subtree counts as 0, so callers need no null check.
    static int heightOf(const Node* node) noexcept { return node == nullptr ? 0 : node->height; }
    static int balanceFactor(const Node* node) noexcept;
    static void updateHeight(Node& node) noexcept;
    static std::unique_ptr<Node> rotateRight(std::unique_ptr<Node> y);
    static std::unique_ptr<Node> rotateLeft(std::unique_ptr<Node> x);
    static std::unique_ptr<Node> rebalance(std::unique_ptr<Node> node);
    static std::unique_ptr<Node> insertNode(std::unique_ptr<Node> node, Course& course,
                                            const Course*& stored, bool& inserted);

    std::unique_ptr<Node> root_;
    std::size_t size_ = 0;
};

}  // namespace planner
