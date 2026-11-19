// ============================================================================
// text.cpp
// Programmer: Michael Soto
// Date: November 18, 2026
// Version: 2.0.0
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
// Origin: the trim and toUpper helpers in ProjectTwo.cpp (CS 300 Project Two, June 2026).
//
// Intent:
//   Implement the text helpers declared in text.hpp.
//
// Decision:
//   toUpper converts each byte through unsigned char before calling std::toupper, because
//   passing a negative char (any byte above 127 on a signed-char compiler) is undefined
//   behavior.
// ============================================================================
#include "planner/text.hpp"

#include <algorithm>
#include <cctype>

namespace planner {

std::string trim(std::string_view text) {
    constexpr std::string_view whitespace = " \t\r\n";
    const std::size_t start = text.find_first_not_of(whitespace);
    if (start == std::string_view::npos) {
        return {};  // empty or all whitespace
    }
    const std::size_t end = text.find_last_not_of(whitespace);
    return std::string(text.substr(start, end - start + 1));
}

std::string toUpper(std::string_view text) {
    std::string result(text);
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
    return result;
}

}  // namespace planner
