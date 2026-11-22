// ============================================================================
// text.cpp
// Programmer: Michael Soto
// Date: November 22, 2026
// Version: 2.4.2
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
// Origin: the trim and toUpper helpers in ProjectTwo.cpp (CS 300 Project Two, June 2026).
//
// Intent:
//   Implement the text helpers declared in text.hpp.
//
// Decision:
//   toUpper converts each byte through unsigned char before calling std::toupper, because
//   passing a negative char (any byte above 127 on a signed-char compiler) is undefined
//   behavior. The UTF-8 check decodes each code point by hand instead of using a locale,
//   because locale behavior differs between Windows and Linux and the rule has to be the
//   same on both. It visits each byte once: O(n).
// ============================================================================
#include "planner/text.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>

namespace planner {

// Removes spaces, tabs and line breaks from both ends. '\r' is included so a Windows line
// ending never leaves a stray character on the last field, as the CS 300 trim explained.
std::string trim(std::string_view text) {
    constexpr std::string_view whitespace = " \t\r\n";
    const std::size_t start = text.find_first_not_of(whitespace);
    if (start == std::string_view::npos) {
        return {};  // empty or all whitespace
    }
    const std::size_t end = text.find_last_not_of(whitespace);
    return std::string(text.substr(start, end - start + 1));
}

// Uppercase copy of the text, so "csci400" typed at the menu still finds CSCI400. The
// cast to unsigned char matters: toupper on a negative char (any UTF-8 byte) is undefined.
std::string toUpper(std::string_view text) {
    std::string result(text);
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char ch) { return static_cast<char>(std::toupper(ch)); });
    return result;
}

// Allowlist check for a course number: 2 to 4 uppercase letters, then exactly 3 digits.
// Anything else is refused rather than cleaned up, following the OWASP advice to accept
// only known-good input.
bool isCourseNumber(std::string_view text) {
    if (text.size() < 5 || text.size() > 7) {
        return false;
    }
    const std::size_t letters = text.size() - 3;  // 2 to 4 letters, then 3 digits
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char ch = text[i];
        const bool ok = i < letters ? (ch >= 'A' && ch <= 'Z') : (ch >= '0' && ch <= '9');
        if (!ok) {
            return false;
        }
    }
    return true;
}

// Says why a title is unsafe to print, or returns nothing when it is safe. It decodes the
// UTF-8 itself instead of trusting it, because CWE-150 escape codes can hide inside
// malformed or overlong sequences that a byte-by-byte check would miss.
std::optional<std::string> describeUnsafeText(std::string_view text) {
    const std::string notUtf8 = "is not valid UTF-8 text";
    const std::string control = "contains a control character";
    std::size_t i = 0;
    while (i < text.size()) {
        const auto lead = static_cast<unsigned char>(text[i]);
        if (lead < 0x20 || lead == 0x7F) {
            return control;  // C0 controls (escape, tab, line breaks) and DEL
        }
        if (lead < 0x80) {
            ++i;  // plain ASCII
            continue;
        }
        // Decode one multi-byte UTF-8 sequence: the lead byte gives its length.
        std::size_t length = 0;
        std::uint32_t codePoint = 0;
        if ((lead & 0xE0) == 0xC0) {
            length = 2;
            codePoint = lead & 0x1Fu;
        } else if ((lead & 0xF0) == 0xE0) {
            length = 3;
            codePoint = lead & 0x0Fu;
        } else if ((lead & 0xF8) == 0xF0) {
            length = 4;
            codePoint = lead & 0x07u;
        } else {
            return notUtf8;  // a continuation byte or an invalid lead byte
        }
        if (i + length > text.size()) {
            return notUtf8;  // the sequence is cut off
        }
        for (std::size_t k = 1; k < length; ++k) {
            const auto next = static_cast<unsigned char>(text[i + k]);
            if ((next & 0xC0) != 0x80) {
                return notUtf8;
            }
            codePoint = (codePoint << 6) | (next & 0x3Fu);
        }
        // Each length has a smallest legal value; anything below it is an "overlong" form
        // that some decoders accept, so it can hide a character from a simpler check.
        constexpr std::uint32_t kSmallest[] = {0, 0, 0x80, 0x800, 0x10000};
        if (codePoint < kSmallest[length] || codePoint > 0x10FFFF ||
            (codePoint >= 0xD800 && codePoint <= 0xDFFF)) {
            return notUtf8;
        }
        if (codePoint <= 0x9F) {
            return control;  // C1 controls, including CSI (U+009B), which starts an escape
        }
        if ((codePoint >= 0x202A && codePoint <= 0x202E) ||
            (codePoint >= 0x2066 && codePoint <= 0x2069)) {
            return "contains a text-direction control character";
        }
        i += length;
    }
    return std::nullopt;
}

}  // namespace planner
