#include "maze.hpp"

namespace relay {

namespace {

constexpr int rowStep[4] = {-1, 0, 1, 0};
constexpr int colStep[4] = {0, 1, 0, -1};

bool isRoomIndex(int value) {
    return value >= 1 && value <= mazeSize - 2 && value % 2 == 1;
}

}

std::vector<Cell> mazeRooms() {
    std::vector<Cell> rooms;
    for (int r = 1; r < mazeSize; r += 2) {
        for (int c = 1; c < mazeSize; c += 2) rooms.push_back(Cell{r, c});
    }
    return rooms;
}

Maze carveMaze(std::mt19937& rng) {
    Maze maze;
    maze.terrain.assign(mazeSize, std::string(mazeSize, '#'));
    std::vector<std::vector<bool>> visited(mazeSize, std::vector<bool>(mazeSize, false));
    std::vector<Cell> stack;
    int rooms = 0;
    int passages = 0;

    maze.terrain[1][1] = '.';
    visited[1][1] = true;
    rooms = 1;
    stack.push_back(Cell{1, 1});

    while (!stack.empty()) {
        const Cell top = stack.back();
        std::vector<Cell> candidates;
        for (int d = 0; d < 4; ++d) {
            const Cell next{top.row + 2 * rowStep[d], top.col + 2 * colStep[d]};
            if (!isRoomIndex(next.row) || !isRoomIndex(next.col)) continue;
            if (visited[next.row][next.col]) continue;
            candidates.push_back(next);
        }
        if (candidates.empty()) {
            stack.pop_back();
            continue;
        }
        const Cell next = candidates[rng() % candidates.size()];
        const Cell between{(top.row + next.row) / 2, (top.col + next.col) / 2};
        maze.terrain[between.row][between.col] = '.';
        maze.terrain[next.row][next.col] = '.';
        visited[next.row][next.col] = true;
        ++rooms;
        ++passages;
        stack.push_back(next);
    }

    const int reachable = static_cast<int>(reachableCells(maze.terrain, Cell{1, 1}).size());
    maze.stats = {rooms, passages, reachable, rooms == 9 && passages == 8 && reachable == 17};
    return maze;
}

}
