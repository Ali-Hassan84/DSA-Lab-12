#pragma once

#include "pathfinding.hpp"
#include "relay_support.hpp"

#include <array>
#include <deque>
#include <string>
#include <vector>

namespace relay {

enum class Role { Engineer = 0, Scout = 1, Runner = 2 };

inline constexpr std::array<Role, 3> allRoles = {Role::Engineer, Role::Scout, Role::Runner};

const char* roleName(Role role);
int roleIndex(Role role);

std::vector<Plans::Command>& planOf(Plans& plans, Role role);
const std::vector<Plans::Command>& planOf(const Plans& plans, Role role);
Cell startOf(const Level& level, Role role);
Cell plannedEnd(const Level& level, const Plans& plans, Role role);

struct PlanEdit {
    bool ok;
    int moves;
    std::string message;
};

PlanEdit appendRoute(const Level& level, Plans& plans, Role role, Cell destination);
void appendWait(Plans& plans, Role role);
bool removeLast(Plans& plans, Role role);
void clearPlan(Plans& plans, Role role);

struct Queues {
    std::array<std::deque<Plans::Command>, 3> lines;

    std::deque<Plans::Command>& of(Role role);
    const std::deque<Plans::Command>& of(Role role) const;
};

Queues buildQueues(const Plans& plans);

}
