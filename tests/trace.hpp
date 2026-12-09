#pragma once

#include "check.hpp"
#include "simulation.hpp"

inline relay::ReplayResult runWithTrace(relay::Simulation& sim, bool showBoard) {
    relay::ReplayResult result = relay::ReplayResult::Running;
    if (showBoard) std::cout << "Initial board\n" << sim.boardText() << "\n";
    while (result == relay::ReplayResult::Running) {
        result = sim.stepTick();
        for (const auto& line : sim.lastTickTrace()) std::cout << line << "\n";
        if (showBoard) std::cout << sim.boardText() << "\n";
    }
    return result;
}
