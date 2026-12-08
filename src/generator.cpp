#include "generator.hpp"

#include "maze.hpp"
#include "pathfinding.hpp"
#include "simulation.hpp"

#include <memory>
#include <random>

namespace relay {

namespace {

std::vector<Plans::Command> toCommands(const std::vector<Cell>& route, std::size_t from) {
    std::vector<Plans::Command> commands;
    for (std::size_t i = from; i < route.size(); ++i) commands.push_back(route[i]);
    return commands;
}

bool buildAttempt(
    std::mt19937& rng, bool forceReject, GeneratedMission& result, std::string& reason) {
    const Maze maze = carveMaze(rng);
    if (!maze.stats.valid) {
        reason = "maze checks failed";
        return false;
    }

    const std::vector<Cell> rooms = mazeRooms();
    const Cell start = rooms[rng() % rooms.size()];

    const auto dist = distanceMap(maze.terrain, start);
    Cell farthest = start;
    int best = 0;
    for (int r = 0; r < mazeSize; ++r) {
        for (int c = 0; c < mazeSize; ++c) {
            if (dist[r][c] > best) {
                best = dist[r][c];
                farthest = Cell{r, c};
            }
        }
    }

    const auto walk = findPath(maze.terrain, start, farthest);
    if (!walk) {
        reason = "no route to farthest tile";
        return false;
    }
    std::vector<Cell> route;
    route.push_back(start);
    for (Cell cell : *walk) route.push_back(cell);

    const Cell parking = route.back();
    const Cell exitCell = route[route.size() - 2];
    route.pop_back();

    const int moves = static_cast<int>(route.size()) - 1;
    if (moves < 4) {
        reason = "route shorter than four moves";
        return false;
    }

    const Cell gate = route[moves / 2];
    const Cell core = route[moves / 2 + 1];

    if (findPath(maze.terrain, start, core, gate)) {
        reason = "core reachable with the gate closed";
        return false;
    }

    Level level{};
    level.terrain = maze.terrain;
    level.runner = start;
    level.gate = gate;
    level.core = core;
    level.exit = exitCell;
    level.cartParking = parking;

    const std::vector<Cell> reachable = reachableCells(maze.terrain, start, gate);
    const std::vector<SupportPlacement> placements = supportPlacements(reachable, route);
    if (placements.empty()) {
        reason = "fewer than four off route tiles on the start side";
        return false;
    }

    auto trial = std::make_unique<Simulation>(level);
    ReplayHooks hooks;
    hooks.start = [&trial](const Level& lv, const Plans& plans) {
        trial = std::make_unique<Simulation>(lv);
        trial->setPlans(plans);
        trial->start();
    };
    hooks.step = [&trial, forceReject]() {
        if (forceReject) return ReplayResult::Failed;
        return trial->stepTick();
    };

    for (const SupportPlacement& placement : placements) {
        const auto engineerRoute = findPath(maze.terrain, placement.engineer, placement.plate, gate);
        const auto scoutRoute =
            findPath(maze.terrain, placement.scout, placement.switchTile, gate);
        if (!engineerRoute || !scoutRoute) continue;

        level.engineer = placement.engineer;
        level.plate = placement.plate;
        level.scout = placement.scout;
        level.switchTile = placement.switchTile;

        Plans direct;
        direct.engineer = toCommands(*engineerRoute, 0);
        direct.scout = toCommands(*scoutRoute, 0);
        direct.runner = toCommands(route, 1);

        const auto win = validateReplay(level, direct, hooks);
        if (win) {
            result.level = level;
            result.plans = win->plans;
            result.deliveryTick = win->deliveryTick;
            result.mazeRooms = maze.stats.rooms;
            result.mazePassages = maze.stats.passages;
            result.mazeReachable = maze.stats.reachable;
            result.routeMoves = moves;
            return true;
        }
    }
    reason = "no support placement won the replay";
    return false;
}

}

GeneratedMission generateMission(unsigned seed, bool forceReject, int maxAttempts) {
    GeneratedMission result{};
    result.seed = seed;
    std::mt19937 rng(seed);

    for (int attempt = 1; attempt <= maxAttempts; ++attempt) {
        std::string reason;
        if (buildAttempt(rng, forceReject, result, reason)) {
            result.ok = true;
            result.attempt = attempt;
            result.message = "Generated mission with seed " + std::to_string(seed) +
                             ", accepted on attempt " + std::to_string(attempt);
            return result;
        }
        result.rejections.push_back("Attempt " + std::to_string(attempt) + ": " + reason);
    }

    result.ok = false;
    result.attempt = maxAttempts;
    result.message = "Generation failed after " + std::to_string(maxAttempts) +
                     " attempts. Load the fixed map instead.";
    return result;
}

bool sameLayout(const Level& a, const Level& b) {
    return a.terrain == b.terrain && a.engineer == b.engineer && a.scout == b.scout &&
           a.runner == b.runner && a.plate == b.plate && a.gate == b.gate &&
           a.switchTile == b.switchTile && a.core == b.core && a.exit == b.exit &&
           a.cartParking == b.cartParking;
}

bool samePlans(const Plans& a, const Plans& b) {
    auto equal = [](const std::vector<Plans::Command>& x, const std::vector<Plans::Command>& y) {
        if (x.size() != y.size()) return false;
        for (std::size_t i = 0; i < x.size(); ++i) {
            if (x[i].has_value() != y[i].has_value()) return false;
            if (x[i] && !(*x[i] == *y[i])) return false;
        }
        return true;
    };
    return equal(a.engineer, b.engineer) && equal(a.scout, b.scout) && equal(a.runner, b.runner);
}

}
