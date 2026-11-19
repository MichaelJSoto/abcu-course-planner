// ============================================================================
// test_headers.cpp
// Programmer: Michael Soto
// Date: November 18, 2026
// Version: 2.4.0
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
//
// Intent:
//   Enforce two project rules in every build: each source file opens with the header the
//   capstone requires (programmer, date, version, intent, decision), and no project file
//   uses an em dash or en dash.
//
// Decision:
//   The rules are checked by a test instead of by memory, so a new file without a header
//   fails CI the same way a broken algorithm does. The SNHU originals and third-party code
//   are left out, because they are kept exactly as they were received.
// ============================================================================
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "doctest.h"

namespace fs = std::filesystem;

namespace {

const fs::path kRoot = PLANNER_SOURCE_DIR;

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

bool needsHeader(const fs::path& relative) {
    const std::string extension = relative.extension().string();
    const std::string name = relative.filename().string();
    return extension == ".cpp" || extension == ".hpp" || extension == ".yml" ||
           extension == ".py" || extension == ".ps1" || name == "CMakeLists.txt";
}

}  // namespace

TEST_CASE("every source file has the programmer, date, version, intent and decision header") {
    int checked = 0;
    for (const fs::path& relative : projectFiles()) {
        if (!needsHeader(relative)) {
            continue;
        }
        ++checked;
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
