#pragma once

#include "pathfinding.hpp"

#include <random>
#include <vector>

namespace relay {

struct MazeStats {
    int rooms;
    int passages;
    int reachable;
    bool valid;
};

struct Maze {
    Grid terrain;
    MazeStats stats;
};

inline constexpr int mazeSize = 7;

std::vector<Cell> mazeRooms();
Maze carveMaze(std::mt19937& rng);

}
