#pragma once

#include "relay_support.hpp"

#include <string>
#include <vector>

namespace relay {

inline constexpr int maxGenerationAttempts = 100;

struct GeneratedMission {
    bool ok;
    Level level;
    Plans plans;
    unsigned seed;
    int attempt;
    int deliveryTick;
    int mazeRooms;
    int mazePassages;
    int mazeReachable;
    int routeMoves;
    std::string message;
    std::vector<std::string> rejections;
};

GeneratedMission generateMission(
    unsigned seed, bool forceReject = false, int maxAttempts = maxGenerationAttempts);

bool sameLayout(const Level& a, const Level& b);
bool samePlans(const Plans& a, const Plans& b);

}
