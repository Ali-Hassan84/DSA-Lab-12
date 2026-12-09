#pragma once

#include "relay_support.hpp"

#include <optional>
#include <string>
#include <vector>

namespace relay {

using Grid = std::vector<std::string>;

int rowCount(const Grid& grid);
int colCount(const Grid& grid);
int rowCount(const Level& level);
int colCount(const Level& level);
bool inBounds(const Grid& grid, Cell cell);
bool isFloor(const Grid& grid, Cell cell);
std::string cellName(Cell cell);

std::optional<std::vector<Cell>> findPath(
    const Grid& grid, Cell start, Cell goal, std::optional<Cell> blocked = std::nullopt);
std::optional<std::vector<Cell>> findPath(
    const Level& level, Cell start, Cell goal, std::optional<Cell> blocked = std::nullopt);

std::vector<std::vector<int>> distanceMap(
    const Grid& grid, Cell start, std::optional<Cell> blocked = std::nullopt);
std::vector<Cell> reachableCells(
    const Grid& grid, Cell start, std::optional<Cell> blocked = std::nullopt);

}
