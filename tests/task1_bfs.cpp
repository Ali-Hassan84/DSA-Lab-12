#include "check.hpp"

#include "pathfinding.hpp"
#include "relay_support.hpp"

using namespace relay;

int main() {
    const Level level = trainingLevel();

    std::cout << "Task 1: BFS routing\n\n";

    const auto checkpoint = findPath(level, Cell{2, 0}, Cell{2, 4});
    check(checkpoint.has_value(), "A3 to E3 has a route even with the gate closed");
    if (checkpoint) {
        std::cout << "Route A3 to E3: " << joinPath(*checkpoint) << "\n";
        check(joinPath(*checkpoint) == "B3, C3, D3, E3", "checkpoint route is B3, C3, D3, E3");
        check(!checkpoint->empty() && !(checkpoint->front() == Cell{2, 0}), "starting tile is omitted");
    }

    const auto same = findPath(level, Cell{2, 2}, Cell{2, 2});
    check(same.has_value() && same->empty(), "selecting the current endpoint adds zero moves");

    check(!findPath(level, Cell{2, 0}, Cell{1, 2}).has_value(), "wall target C2 is rejected");
    check(!findPath(level, Cell{2, 0}, Cell{5, 0}).has_value(), "target below the board is rejected");
    check(!findPath(level, Cell{2, 0}, Cell{-1, 3}).has_value(), "target above the board is rejected");
    check(!findPath(level, Cell{2, 0}, Cell{2, 5}).has_value(), "target right of the board is rejected");

    const Grid split = {"..#..", "..#..", "#####"};
    check(!findPath(split, Cell{0, 0}, Cell{0, 3}).has_value(), "unreachable waypoint is rejected");

    const Grid open = {"...", "...", "..."};
    const auto order = findPath(open, Cell{1, 1}, Cell{0, 0});
    check(order.has_value() && joinPath(*order) == "B1, A1",
          "neighbors are examined up, right, down, left (route B2 to A1 goes up first)");

    const auto length = findPath(open, Cell{0, 0}, Cell{2, 2});
    check(length.has_value() && length->size() == 4, "route length is the shortest possible");

    check(!findPath(level, Cell{2, 0}, Cell{2, 4}, level.gate).has_value(),
          "blocking the gate makes E3 unreachable from A3");
    const auto side = findPath(level, Cell{2, 0}, Cell{3, 1}, level.gate);
    check(side.has_value() && side->size() == 2, "A3 to B4 still works with the gate blocked");

    const auto reach = reachableCells(level.terrain, Cell{2, 0});
    check(reach.size() == 10, "all 10 floor tiles are reachable from A3");
    const auto reachBlocked = reachableCells(level.terrain, Cell{2, 0}, level.gate);
    check(reachBlocked.size() == 6, "6 floor tiles are reachable from A3 with the gate blocked");

    const auto dist = distanceMap(level.terrain, Cell{2, 0});
    check(dist[2][4] == 4 && dist[0][0] == -1, "distance map holds 4 for E3 and -1 for a wall");

    return finishChecks();
}
