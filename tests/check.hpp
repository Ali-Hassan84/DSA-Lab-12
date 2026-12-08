#pragma once

#include "pathfinding.hpp"

#include <iostream>
#include <string>
#include <vector>

inline int& failureCount() {
    static int failures = 0;
    return failures;
}

inline void check(bool condition, const std::string& label) {
    std::cout << (condition ? "PASS  " : "FAIL  ") << label << "\n";
    if (!condition) ++failureCount();
}

inline int finishChecks() {
    if (failureCount() == 0) {
        std::cout << "\nAll checks passed\n";
        return 0;
    }
    std::cout << "\nChecks failed: " << failureCount() << "\n";
    return 1;
}

inline std::string joinPath(const std::vector<relay::Cell>& path) {
    std::string text;
    for (std::size_t i = 0; i < path.size(); ++i) {
        if (i > 0) text += ", ";
        text += relay::cellName(path[i]);
    }
    return text.empty() ? "(none)" : text;
}
