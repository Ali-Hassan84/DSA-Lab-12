#include "planner.hpp"

namespace relay {

const char* roleName(Role role) {
    switch (role) {
        case Role::Engineer: return "Engineer";
        case Role::Scout: return "Scout";
        case Role::Runner: return "Runner";
    }
    return "";
}

int roleIndex(Role role) {
    return static_cast<int>(role);
}

std::vector<Plans::Command>& planOf(Plans& plans, Role role) {
    switch (role) {
        case Role::Engineer: return plans.engineer;
        case Role::Scout: return plans.scout;
        default: return plans.runner;
    }
}

const std::vector<Plans::Command>& planOf(const Plans& plans, Role role) {
    switch (role) {
        case Role::Engineer: return plans.engineer;
        case Role::Scout: return plans.scout;
        default: return plans.runner;
    }
}

Cell startOf(const Level& level, Role role) {
    switch (role) {
        case Role::Engineer: return level.engineer;
        case Role::Scout: return level.scout;
        default: return level.runner;
    }
}

Cell plannedEnd(const Level& level, const Plans& plans, Role role) {
    const auto& list = planOf(plans, role);
    for (auto it = list.rbegin(); it != list.rend(); ++it) {
        if (it->has_value()) return **it;
    }
    return startOf(level, role);
}

PlanEdit appendRoute(const Level& level, Plans& plans, Role role, Cell destination) {
    if (!inBounds(level.terrain, destination)) {
        return {false, 0, "Rejected: target is outside the board"};
    }
    if (!isFloor(level.terrain, destination)) {
        return {false, 0, "Rejected: " + cellName(destination) + " is a wall"};
    }
    const Cell from = plannedEnd(level, plans, role);
    const auto route = findPath(level, from, destination);
    if (!route) {
        return {false, 0, "Rejected: " + cellName(destination) + " is unreachable"};
    }
    auto& list = planOf(plans, role);
    for (Cell step : *route) list.push_back(step);
    const int moves = static_cast<int>(route->size());
    return {true, moves,
            std::string(roleName(role)) + ": added " + std::to_string(moves) + " moves to " +
                cellName(destination)};
}

void appendWait(Plans& plans, Role role) {
    planOf(plans, role).push_back(std::nullopt);
}

bool removeLast(Plans& plans, Role role) {
    auto& list = planOf(plans, role);
    if (list.empty()) return false;
    list.pop_back();
    return true;
}

void clearPlan(Plans& plans, Role role) {
    planOf(plans, role).clear();
}

std::deque<Plans::Command>& Queues::of(Role role) {
    return lines[roleIndex(role)];
}

const std::deque<Plans::Command>& Queues::of(Role role) const {
    return lines[roleIndex(role)];
}

Queues buildQueues(const Plans& plans) {
    Queues queues;
    for (Role role : allRoles) {
        const auto& list = planOf(plans, role);
        queues.of(role).assign(list.begin(), list.end());
    }
    return queues;
}

}
