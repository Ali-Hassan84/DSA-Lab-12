#include "check.hpp"

#include "maze.hpp"

using namespace relay;

namespace {

void printMaze(const Grid& terrain) {
    for (const auto& row : terrain) {
        std::cout << "  ";
        for (char ch : row) std::cout << ch << ' ';
        std::cout << "\n";
    }
}

}

int main() {
    std::cout << "Task 5: seeded maze with iterative DFS\n\n";

    const unsigned seeds[] = {1, 7, 42, 2026, 12345};
    for (unsigned seed : seeds) {
        std::mt19937 rng(seed);
        const Maze maze = carveMaze(rng);
        std::cout << "Seed " << seed << "\n";
        printMaze(maze.terrain);
        std::cout << "  rooms visited " << maze.stats.rooms << ", passages carved " << maze.stats.passages
                  << ", floor tiles reachable by BFS " << maze.stats.reachable << "\n\n";
        check(maze.stats.rooms == 9, "seed " + std::to_string(seed) + ": 9 rooms visited");
        check(maze.stats.passages == 8, "seed " + std::to_string(seed) + ": 8 passages carved");
        check(maze.stats.reachable == 17, "seed " + std::to_string(seed) + ": 17 floor tiles reachable");
        bool border = true;
        for (int i = 0; i < mazeSize; ++i) {
            if (maze.terrain[0][i] != '#' || maze.terrain[mazeSize - 1][i] != '#' ||
                maze.terrain[i][0] != '#' || maze.terrain[i][mazeSize - 1] != '#') {
                border = false;
            }
        }
        check(border, "seed " + std::to_string(seed) + ": outer border intact");
    }

    bool allValid = true;
    for (unsigned seed = 1; seed <= 2000; ++seed) {
        std::mt19937 rng(seed);
        if (!carveMaze(rng).stats.valid) allValid = false;
    }
    check(allValid, "seeds 1 to 2000 all produce 9 rooms, 8 passages and 17 reachable floor tiles");

    std::mt19937 a(99);
    std::mt19937 b(99);
    check(carveMaze(a).terrain == carveMaze(b).terrain, "the same seed carves the same maze");
    const Maze second = carveMaze(a);
    check(second.stats.valid, "a second maze from the same generator is also valid");

    bool varied = false;
    std::mt19937 first(1);
    const Grid base = carveMaze(first).terrain;
    for (unsigned seed = 2; seed < 30; ++seed) {
        std::mt19937 rng(seed);
        if (carveMaze(rng).terrain != base) varied = true;
    }
    check(varied, "different seeds produce different mazes");

    return finishChecks();
}
