// ============================================================================
// main.cpp
// Programmer: Michael Soto
// Date: November 18, 2026
// Version: 2.0.0
// Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
// Origin: main in ProjectTwo.cpp (CS 300 Project Two, June 2026).
//
// Intent:
//   Start the advising menu, optionally with a catalog file named on the command line.
//
// Decision:
//   CS 300 hard-coded one file name in the working folder (code review finding A4). The
//   program now accepts a catalog path as its only argument, and without one it looks for
//   abcu_catalog.csv next to where it is run and then in the repository's data folder, so
//   it works the same from the build folder, from the repository root, or from VS Code.
// ============================================================================
#include <filesystem>
#include <iostream>
#include <string>
#include <string_view>
#include <system_error>

#include "planner/menu.hpp"

namespace {

constexpr std::string_view kUsage =
    "Usage: abcu_planner [catalog.csv]\n"
    "  catalog.csv   the catalog that menu option 1 loads when you press Enter\n"
    "  --help        show this message\n"
    "  --version     show the program version\n";

// The first default location that exists, or the plain file name if none does.
std::string findDefaultCatalog() {
    for (const char* candidate : {"abcu_catalog.csv", "data/abcu_catalog.csv"}) {
        std::error_code error;  // a permission problem just means "not here"
        if (std::filesystem::is_regular_file(candidate, error)) {
            return candidate;
        }
    }
    return "abcu_catalog.csv";
}

}  // namespace

int main(int argc, char* argv[]) {
    if (argc > 2) {
        std::cerr << kUsage;
        return 2;
    }
    std::string catalogPath;
    if (argc == 2) {
        const std::string_view argument = argv[1];
        if (argument == "--help" || argument == "-h") {
            std::cout << kUsage;
            return 0;
        }
        if (argument == "--version") {
            std::cout << "abcu_planner " << PLANNER_VERSION << "\n";
            return 0;
        }
        if (!argument.empty() && argument.front() == '-') {
            std::cerr << "Unknown option " << argument << "\n" << kUsage;
            return 2;
        }
        catalogPath = std::string(argument);
    } else {
        catalogPath = findDefaultCatalog();
    }

    planner::Menu menu(std::cin, std::cout, catalogPath);
    menu.run();
    return 0;
}
