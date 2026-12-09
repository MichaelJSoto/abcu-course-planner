// ============================================================================
// course_tree.cpp
// Programmer: Michael Soto
// Date: December 1, 2026
// Version: 2.4.4
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
// Origin: the CourseBST class in ProjectTwo.cpp (CS 300 Project Two, June 2026).
//
// Intent:
//   Implement the AVL insertion, rotations, lookup and invariant check declared in
//   course_tree.hpp.
//
// Decision:
//   Rotations take and return std::unique_ptr, so ownership moves with each pointer change
//   and no step can leave a node without an owner. Insertion is recursive because AVL keeps
//   the depth under about 25 levels even at 100,000 courses, so the call stack stays small.
// ============================================================================
#include "planner/course_tree.hpp"

#include <algorithm>
#include <string>

namespace planner {

// Balance factor = left height minus right height. The AVL rule keeps it in [-1, 1] for
// every node; a value outside that range triggers a rotation.
int CourseTree::balanceFactor(const Node* node) noexcept {
    return node == nullptr ? 0 : heightOf(node->left.get()) - heightOf(node->right.get());
}

// Recompute a node's height from its children after a change below it.
void CourseTree::updateHeight(Node& node) noexcept {
    node.height = 1 + std::max(heightOf(node.left.get()), heightOf(node.right.get()));
}

// Right rotation around y (fixes a left-heavy subtree). Returns the new subtree root.
// (The drawing sits in a block comment because a line comment that ends in a backslash
// would continue onto the next line.)
/*
           y               x
          / \             / \
         x   T3   -->    T1  y
        / \                 / \
       T1  T2             T2  T3
*/
std::unique_ptr<CourseTree::Node> CourseTree::rotateRight(std::unique_ptr<Node> y) {
    std::unique_ptr<Node> x = std::move(y->left);
    y->left = std::move(x->right);  // T2 moves under y
    updateHeight(*y);               // y is now lower, so update it first
    x->right = std::move(y);
    updateHeight(*x);
    return x;
}

// Left rotation around x (fixes a right-heavy subtree), the mirror image of rotateRight:
// x's right child y becomes the subtree root, x becomes y's left child, and y's old left
// subtree T2 moves under x. Returns the new subtree root.
std::unique_ptr<CourseTree::Node> CourseTree::rotateLeft(std::unique_ptr<Node> x) {
    std::unique_ptr<Node> y = std::move(x->right);
    x->right = std::move(y->left);  // T2 moves under x
    updateHeight(*x);
    y->left = std::move(x);
    updateHeight(*y);
    return y;
}

// Restore the AVL rule at one node. There are four cases; the child's own balance factor
// tells a straight case (one rotation) from a zigzag case (two rotations).
std::unique_ptr<CourseTree::Node> CourseTree::rebalance(std::unique_ptr<Node> node) {
    const int balance = balanceFactor(node.get());
    if (balance > 1) {
        if (balanceFactor(node->left.get()) < 0) {
            node->left = rotateLeft(std::move(node->left));  // Left-Right: straighten first
        }
        return rotateRight(std::move(node));  // Left-Left
    }
    if (balance < -1) {
        if (balanceFactor(node->right.get()) > 0) {
            node->right = rotateRight(std::move(node->right));  // Right-Left: straighten first
        }
        return rotateLeft(std::move(node));  // Right-Right
    }
    return node;  // already balanced
}

// Standard BST insertion, then height update and rebalance on the way back up.
std::unique_ptr<CourseTree::Node> CourseTree::insertNode(std::unique_ptr<Node> node, Course& course,
                                                         const Course*& stored, bool& inserted) {
    if (node == nullptr) {
        auto fresh = std::make_unique<Node>(std::move(course));
        stored = &fresh->course;
        inserted = true;
        return fresh;
    }
    const int order = course.number.compare(node->course.number);
    if (order < 0) {
        node->left = insertNode(std::move(node->left), course, stored, inserted);
    } else if (order > 0) {
        node->right = insertNode(std::move(node->right), course, stored, inserted);
    } else {
        stored = &node->course;  // duplicate number: keep the existing course untouched
        return node;
    }
    if (!inserted) {
        return node;  // nothing below changed shape, so no height can have changed
    }
    updateHeight(*node);
    return rebalance(std::move(node));
}

// Public insert: runs the recursive insertNode from the root and keeps the running count
// that size() reads in O(1) (finding A3: CS 300 counted by copying the whole tree).
std::pair<const Course*, bool> CourseTree::insert(Course course) {
    const Course* stored = nullptr;
    bool inserted = false;
    root_ = insertNode(std::move(root_), course, stored, inserted);
    if (inserted) {
        ++size_;
    }
    return {stored, inserted};
}

// Lookup walks one path from the root down. The tree stays balanced, so the path is
// O(log n) long. A loop instead of recursion, because nothing needs to happen on the way back.
const Course* CourseTree::find(std::string_view number) const {
    const Node* current = root_.get();
    while (current != nullptr) {
        const int order = number.compare(current->course.number);
        if (order == 0) {
            return &current->course;
        }
        // Smaller numbers live to the left, larger to the right.
        current = order < 0 ? current->left.get() : current->right.get();
    }
    return nullptr;
}

// The root's stored height is the height of the whole tree, so this is O(1).
int CourseTree::height() const noexcept {
    return heightOf(root_.get());
}

// An in-order walk visits keys in sorted order, which is why CS 300 chose a tree: the
// sorted course list costs O(n) with no sort step. reserve() avoids regrowing the vector.
std::vector<const Course*> CourseTree::inOrder() const {
    std::vector<const Course*> courses;
    courses.reserve(size_);
    forEachInOrder([&courses](const Course& course) { courses.push_back(&course); });
    return courses;
}

// Test helper that proves the tree is a valid AVL tree after every change, in O(n). It
// checks keys against bounds, not only against children, because a node can sit on the
// correct side of its parent and still be on the wrong side of a grandparent.
bool CourseTree::checkInvariants() const {
    // Walk the tree with an explicit stack, checking each node against the key bounds its
    // ancestors impose and against its children's stored heights.
    struct Frame {
        const Node* node;
        const std::string* low;   // every key here must be greater than this (if set)
        const std::string* high;  // and less than this (if set)
    };
    // Start at the root with no bounds; an empty tree has nothing to check.
    std::vector<Frame> stack;
    if (root_ != nullptr) {
        stack.push_back({root_.get(), nullptr, nullptr});
    }
    std::size_t counted = 0;
    while (!stack.empty()) {
        const Frame frame = stack.back();
        stack.pop_back();
        const Node& node = *frame.node;
        ++counted;
        // The key must sit strictly between the bounds handed down from its ancestors.
        if (frame.low != nullptr && !(*frame.low < node.course.number)) return false;
        if (frame.high != nullptr && !(node.course.number < *frame.high)) return false;
        // The stored height must be correct, and the two subtrees may differ by at most one.
        const int expected = 1 + std::max(heightOf(node.left.get()), heightOf(node.right.get()));
        if (node.height != expected) return false;
        const int balance = balanceFactor(&node);
        if (balance < -1 || balance > 1) return false;
        // A left child inherits the low bound and gets this key as its high bound; a right
        // child is the mirror image.
        if (node.left != nullptr) {
            stack.push_back({node.left.get(), frame.low, &node.course.number});
        }
        if (node.right != nullptr) {
            stack.push_back({node.right.get(), &node.course.number, frame.high});
        }
    }
    // Every node was visited once, so the count must equal the size the tree reports.
    return counted == size_;
}

}  // namespace planner
