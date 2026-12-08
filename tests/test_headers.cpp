// ============================================================================
// test_headers.cpp
// Programmer: Michael Soto
// Date: November 22, 2026
// Version: 2.4.4
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
//
// Intent:
//   Enforce three project rules in every build: each source file opens with the header the
//   capstone requires (programmer, date, version, intent, decision), every function and test
//   case has a comment directly above it, and no project file uses an em dash or en dash.
//
// Decision:
//   The rules are checked by a test instead of by memory, so a new file without a header or a
//   function without a comment fails CI the same way a broken algorithm does. The comment
//   check reads the code line by line and tracks braces instead of using a C++ parser: the
//   code is formatted by clang-format, so a definition always ends its signature with '{',
//   and a small scanner the test can check on its own sample is easier to trust than a new
//   tool. The SNHU originals and third-party code are left out, because they are kept
//   exactly as they were received.
// ============================================================================
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "doctest.h"

namespace fs = std::filesystem;

namespace {

// The repository root, passed in by CMake so the tests can read the project's own files.
const fs::path kRoot = PLANNER_SOURCE_DIR;

// Reads a whole file as bytes, so line endings and UTF-8 come back exactly as stored.
std::string readFile(const fs::path& path) {
    std::ifstream file(path, std::ios::binary);
    std::ostringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

// True for folders whose contents are not the project's own writing.
bool isSkipped(const fs::path& relative) {
    const std::string top = relative.begin()->string();
    return top == ".git" || top == "build" || top == "out" || top == "original" ||
           top == "third_party" || top == ".vs";
}

// Every file the project wrote, as paths relative to the repository root.
std::vector<fs::path> projectFiles() {
    std::vector<fs::path> files;
    for (auto it = fs::recursive_directory_iterator(kRoot);
         it != fs::recursive_directory_iterator(); ++it) {
        const fs::path relative = fs::relative(it->path(), kRoot);
        if (isSkipped(relative)) {
            if (it->is_directory()) {
                it.disable_recursion_pending();
            }
            continue;
        }
        if (it->is_regular_file()) {
            files.push_back(relative);
        }
    }
    return files;
}

// True for the code and build files that must carry the capstone header.
bool needsHeader(const fs::path& relative) {
    const std::string extension = relative.extension().string();
    const std::string name = relative.filename().string();
    return extension == ".cpp" || extension == ".hpp" || extension == ".yml" ||
           extension == ".py" || extension == ".ps1" || name == "CMakeLists.txt";
}

// True for the C++ files whose functions must carry comments: the library, its headers, the
// benchmarks and the tests themselves.
bool needsFunctionComments(const fs::path& relative) {
    const std::string extension = relative.extension().string();
    const std::string top = relative.begin()->string();
    return (extension == ".cpp" || extension == ".hpp") &&
           (top == "src" || top == "include" || top == "bench" || top == "tests");
}

// Removes surrounding spaces and tabs. Line breaks never reach it, because the scanner
// splits the file into lines first.
std::string trimmed(const std::string& text) {
    const auto first = text.find_first_not_of(" \t");
    if (first == std::string::npos) {
        return "";
    }
    const auto last = text.find_last_not_of(" \t");
    return text.substr(first, last - first + 1);
}

// Returns the code on one line with comments removed and the inside of every string and
// character literal emptied, so a brace or semicolon inside them is never counted.
// 'inBlockComment' carries an open /* comment from one line to the next.
std::string codeOnly(const std::string& line, bool& inBlockComment) {
    std::string code;
    for (std::size_t i = 0; i < line.size(); ++i) {
        if (inBlockComment) {
            if (line.compare(i, 2, "*/") == 0) {
                inBlockComment = false;
                ++i;
            }
            continue;
        }
        if (line.compare(i, 2, "//") == 0) {
            break;  // the rest of the line is a comment
        }
        if (line.compare(i, 2, "/*") == 0) {
            inBlockComment = true;
            ++i;
            continue;
        }
        const char ch = line[i];
        code += ch;
        if (ch == '"' || ch == '\'') {
            // Skip to the matching close quote; a backslash escapes the next character.
            for (++i; i < line.size() && line[i] != ch; ++i) {
                if (line[i] == '\\') {
                    ++i;
                }
            }
            code += ch;
        }
    }
    return code;
}

// True when a line is a comment: it starts with // or /*, or is inside or ends a /* block.
bool isCommentLine(const std::string& line) {
    const std::string text = trimmed(line);
    return text.rfind("//", 0) == 0 || text.rfind("/*", 0) == 0 || text.rfind("*", 0) == 0 ||
           (text.size() >= 2 && text.compare(text.size() - 2, 2, "*/") == 0);
}

// The part of a declaration after a leading "template <...>", found by matching angle
// brackets, so a default template argument's '=' is not mistaken for an initializer.
std::string withoutTemplateHeader(const std::string& head) {
    if (head.rfind("template", 0) != 0) {
        return head;
    }
    int depth = 0;
    for (std::size_t i = 0; i < head.size(); ++i) {
        if (head[i] == '<') {
            ++depth;
        } else if (head[i] == '>' && --depth == 0) {
            return trimmed(head.substr(i + 1));
        }
    }
    return head;
}

// True when 'text' starts with 'word' followed by a space, a brace or the end.
bool startsWithWord(const std::string& text, const std::string& word) {
    return text.rfind(word, 0) == 0 &&
           (text.size() == word.size() || text[word.size()] == ' ' || text[word.size()] == '{');
}

// One function or test case with no comment directly above it.
struct MissingComment {
    std::size_t line = 0;  // 1-based line where its declaration starts
    std::string text;      // that line, for the failure message
};

// What the scanner found in one file.
struct CommentScan {
    std::size_t definitions = 0;  // functions and test cases defined in the file
    std::vector<MissingComment> missing;
};

// Finds every function and test case defined at namespace scope or directly inside a class,
// and reports the ones whose first line is not directly below a comment line.
//
// How it works: a stack records what each open brace belongs to (a namespace, a type, or a
// body such as a function or an initializer). Text is collected while the scanner is outside
// any body; a ';' ends a declaration, and a '{' ends a definition, whose collected text then
// says what it is. A definition is a function when its text has a '(' and no '=' before it
// ("operator=" aside); TEST_CASE("...") fits that rule too. Lambdas, loops and SUBCASEs sit
// inside bodies and are never collected. O(n) in the length of the file.
CommentScan scanForMissingComments(const std::string& source) {
    enum class Scope { Namespace, Type, Body };
    std::vector<std::string> lines;
    std::istringstream input(source);
    for (std::string line; std::getline(input, line);) {
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        lines.push_back(line);
    }

    CommentScan scan;
    std::vector<Scope> scopes;
    std::string declaration;            // text collected since the last declaration ended
    std::size_t declarationStart = 0;   // index of the line where that text began
    bool inBlockComment = false;
    const auto outsideBodies = [&scopes] {
        return std::find(scopes.begin(), scopes.end(), Scope::Body) == scopes.end();
    };

    // Read the file line by line, with comments and string contents removed first.
    for (std::size_t index = 0; index < lines.size(); ++index) {
        const std::string code = codeOnly(lines[index], inBlockComment);
        const std::string text = trimmed(code);
        if (outsideBodies()) {
            if (text.empty() || text[0] == '#') {
                continue;  // blank, comment-only and preprocessor lines start nothing
            }
            if (text == "public:" || text == "private:" || text == "protected:") {
                declaration.clear();
                continue;
            }
        }
        // Then character by character: braces open and close scopes, and any other text
        // outside a body is collected as the declaration that the next brace belongs to.
        for (const char ch : code) {
            if (ch == '{') {
                if (!outsideBodies()) {
                    scopes.push_back(Scope::Body);
                    continue;
                }
                // Decide what this brace opens from the text in front of it.
                const std::string head = withoutTemplateHeader(trimmed(declaration));
                const std::size_t paren = head.find('(');
                const std::string beforeParen = head.substr(0, paren);
                if (startsWithWord(head, "namespace")) {
                    scopes.push_back(Scope::Namespace);
                } else if (paren == std::string::npos) {
                    const bool isType = startsWithWord(head, "class") ||
                                        startsWithWord(head, "struct") ||
                                        startsWithWord(head, "union") ||
                                        startsWithWord(head, "enum");
                    scopes.push_back(isType ? Scope::Type : Scope::Body);
                } else if (beforeParen.find('=') != std::string::npos &&
                           beforeParen.find("operator") == std::string::npos) {
                    scopes.push_back(Scope::Body);  // an initializer such as "x = f({...})"
                } else {
                    // A parenthesis and no '=' means a function or test case body: count it,
                    // and record it if the line above its first line is not a comment.
                    ++scan.definitions;
                    if (declarationStart == 0 || !isCommentLine(lines[declarationStart - 1])) {
                        scan.missing.push_back(
                            {declarationStart + 1, trimmed(lines[declarationStart])});
                    }
                    scopes.push_back(Scope::Body);
                }
                declaration.clear();
            } else if (ch == '}') {
                // A closing brace ends the innermost scope.
                if (!scopes.empty()) {
                    scopes.pop_back();
                }
                declaration.clear();
            } else if (outsideBodies()) {
                const bool isSpace = ch == ' ' || ch == '\t';
                if (ch == ';') {
                    declaration.clear();
                } else if (!declaration.empty() || !isSpace) {  // leading space starts nothing
                    if (declaration.empty()) {
                        declarationStart = index;
                    }
                    declaration += ch;
                }
            }
        }
        if (outsideBodies() && !declaration.empty()) {
            declaration += ' ';  // a signature that continues on the next line
        }
    }
    return scan;
}

}  // namespace

// Finding A5: the CS 300 header had no version, intent or decision. Checked on every build.
TEST_CASE("every source file has the programmer, date, version, intent and decision header") {
    int checked = 0;
    for (const fs::path& relative : projectFiles()) {
        if (!needsHeader(relative)) {
            continue;
        }
        ++checked;
        // The header must sit at the top, so only the first 2,500 characters are searched.
        const std::string text = readFile(kRoot / relative);
        const std::string head = text.substr(0, 2500);
        INFO("file: " << relative.generic_string());
        CHECK(head.find("Programmer: Michael Soto") != std::string::npos);
        CHECK(head.find("Date: ") != std::string::npos);
        CHECK(head.find("Version: ") != std::string::npos);
        CHECK(head.find("Intent:") != std::string::npos);
        CHECK(head.find("Decision:") != std::string::npos);
    }
    CHECK(checked > 10);
}

// Project rule (CONTRIBUTING.md): every function and test case explains itself with a comment.
TEST_CASE("every function and test case has a comment directly above it") {
    // The scanner itself, on a sample: one bare function, one commented, one test case.
    const CommentScan sample = scanForMissingComments(
        "namespace demo {\n"
        "\n"
        "int bare(int limit = 3) {\n"
        "    return limit;\n"
        "}\n"
        "\n"
        "// Says why it exists.\n"
        "int commented() {\n"
        "    auto inner = [] { return 2; };\n"
        "    return inner();\n"
        "}\n"
        "\n"
        "}  // namespace demo\n"
        "\n"
        "TEST_CASE(\"a { brace in a name\") {\n"
        "}\n");
    CHECK(sample.definitions == 3);
    REQUIRE(sample.missing.size() == 2);
    CHECK(sample.missing[0].line == 3);
    CHECK(sample.missing[1].line == 15);

    // Every project C++ file.
    std::size_t definitions = 0;
    for (const fs::path& relative : projectFiles()) {
        if (!needsFunctionComments(relative)) {
            continue;
        }
        const CommentScan scan = scanForMissingComments(readFile(kRoot / relative));
        definitions += scan.definitions;
        for (const MissingComment& gap : scan.missing) {
            FAIL_CHECK(relative.generic_string() << ":" << gap.line
                                                 << " has no comment above: " << gap.text);
        }
    }
    CHECK(definitions > 150);  // guards against a scanner that silently finds nothing
}

// Project writing rule: plain punctuation in code, comments and documents.
TEST_CASE("no project file contains an em dash or an en dash") {
    const std::string emDash = "\xE2\x80\x94";
    const std::string enDash = "\xE2\x80\x93";
    for (const fs::path& relative : projectFiles()) {
        const std::string extension = relative.extension().string();
        if (extension == ".png" || extension == ".docx" || extension == ".zip") {
            continue;
        }
        const std::string text = readFile(kRoot / relative);
        INFO("file: " << relative.generic_string());
        CHECK(text.find(emDash) == std::string::npos);
        CHECK(text.find(enDash) == std::string::npos);
    }
}
