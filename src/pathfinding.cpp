#include "pathfinding.hpp"

#include <algorithm>
#include <queue>

namespace relay {

namespace {

constexpr int rowStep[4] = {-1, 0, 1, 0};
constexpr int colStep[4] = {0, 1, 0, -1};

}

int rowCount(const Grid& grid) {
    return static_cast<int>(grid.size());
}

int colCount(const Grid& grid) {
    return grid.empty() ? 0 : static_cast<int>(grid[0].size());
}

int rowCount(const Level& level) {
    return rowCount(level.terrain);
}

int colCount(const Level& level) {
    return colCount(level.terrain);
}

bool inBounds(const Grid& grid, Cell cell) {
    return cell.row >= 0 && cell.row < rowCount(grid) && cell.col >= 0 && cell.col < colCount(grid);
}

bool isFloor(const Grid& grid, Cell cell) {
    return inBounds(grid, cell) && grid[cell.row][cell.col] != '#';
}

std::string cellName(Cell cell) {
    return std::string(1, static_cast<char>('A' + cell.col)) + std::to_string(cell.row + 1);
}

std::optional<std::vector<Cell>> findPath(
    const Grid& grid, Cell start, Cell goal, std::optional<Cell> blocked) {
    if (!isFloor(grid, start) || !isFloor(grid, goal)) return std::nullopt;
    if (blocked && (*blocked == start || *blocked == goal)) return std::nullopt;
    if (start == goal) return std::vector<Cell>{};

    const int rows = rowCount(grid);
    const int cols = colCount(grid);
    std::vector<std::vector<bool>> visited(rows, std::vector<bool>(cols, false));
    std::vector<std::vector<Cell>> parent(rows, std::vector<Cell>(cols, Cell{-1, -1}));
    std::queue<Cell> frontier;

    visited[start.row][start.col] = true;
    frontier.push(start);

    while (!frontier.empty()) {
        const Cell current = frontier.front();
        frontier.pop();
        for (int d = 0; d < 4; ++d) {
            const Cell next{current.row + rowStep[d], current.col + colStep[d]};
            if (!isFloor(grid, next)) continue;
            if (blocked && next == *blocked) continue;
            if (visited[next.row][next.col]) continue;
            visited[next.row][next.col] = true;
            parent[next.row][next.col] = current;
            if (next == goal) {
                std::vector<Cell> route;
                Cell walk = goal;
                while (!(walk == start)) {
                    route.push_back(walk);
                    walk = parent[walk.row][walk.col];
                }
                std::reverse(route.begin(), route.end());
                return route;
            }
            frontier.push(next);
        }
    }
    return std::nullopt;
}

std::optional<std::vector<Cell>> findPath(
    const Level& level, Cell start, Cell goal, std::optional<Cell> blocked) {
    return findPath(level.terrain, start, goal, blocked);
}

std::vector<std::vector<int>> distanceMap(
    const Grid& grid, Cell start, std::optional<Cell> blocked) {
    const int rows = rowCount(grid);
    const int cols = colCount(grid);
    std::vector<std::vector<int>> dist(rows, std::vector<int>(cols, -1));
    if (!isFloor(grid, start)) return dist;
    if (blocked && *blocked == start) return dist;

    std::queue<Cell> frontier;
    dist[start.row][start.col] = 0;
    frontier.push(start);
    while (!frontier.empty()) {
        const Cell current = frontier.front();
        frontier.pop();
        for (int d = 0; d < 4; ++d) {
            const Cell next{current.row + rowStep[d], current.col + colStep[d]};
            if (!isFloor(grid, next)) continue;
            if (blocked && next == *blocked) continue;
            if (dist[next.row][next.col] != -1) continue;
            dist[next.row][next.col] = dist[current.row][current.col] + 1;
            frontier.push(next);
        }
    }
    return dist;
}

std::vector<Cell> reachableCells(const Grid& grid, Cell start, std::optional<Cell> blocked) {
    const auto dist = distanceMap(grid, start, blocked);
    std::vector<Cell> cells;
    for (int r = 0; r < rowCount(grid); ++r) {
        for (int c = 0; c < colCount(grid); ++c) {
            if (dist[r][c] >= 0) cells.push_back(Cell{r, c});
        }
    }
    return cells;
}

}
