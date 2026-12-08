#include "check.hpp"

#include "planner.hpp"
#include "relay_support.hpp"

using namespace relay;

namespace {

std::string planText(const std::vector<Plans::Command>& list) {
    std::string text;
    for (std::size_t i = 0; i < list.size(); ++i) {
        if (i > 0) text += " ";
        text += list[i] ? cellName(*list[i]) : "Wait";
    }
    return text.empty() ? "(empty)" : text;
}

}

int main() {
    const Level level = trainingLevel();
    std::cout << "Task 2: command lists and FIFO queues\n\n";

    Plans plans;
    const PlanEdit first = appendRoute(level, plans, Role::Runner, Cell{2, 2});
    check(first.ok && first.moves == 2, "Runner route A3 to C3 adds 2 moves");
    check(plannedEnd(level, plans, Role::Runner) == Cell{2, 2}, "planned endpoint is C3");

    const PlanEdit second = appendRoute(level, plans, Role::Runner, Cell{2, 4});
    check(second.ok && second.moves == 2, "next route starts from C3 and adds 2 moves");
    check(planText(plans.runner) == "B3 C3 D3 E3", "Runner list is B3 C3 D3 E3");

    appendWait(plans, Role::Runner);
    check(plannedEnd(level, plans, Role::Runner) == Cell{2, 4}, "Wait leaves the planned position unchanged");
    check(plans.runner.size() == 5 && !plans.runner.back().has_value(), "Wait is stored as an idle command");

    const Plans before = plans;
    const PlanEdit wall = appendRoute(level, plans, Role::Runner, Cell{1, 2});
    check(!wall.ok && planText(plans.runner) == planText(before.runner), "wall waypoint C2 is rejected and the list is intact");
    std::cout << "Message: " << wall.message << "\n";
    const PlanEdit outside = appendRoute(level, plans, Role::Runner, Cell{9, 9});
    check(!outside.ok && plans.runner.size() == before.runner.size(), "out of bounds waypoint is rejected and the list is intact");
    std::cout << "Message: " << outside.message << "\n";

    Plans scoutPlan;
    const PlanEdit none = appendRoute(level, scoutPlan, Role::Scout, level.scout);
    check(none.ok && none.moves == 0 && scoutPlan.scout.empty(), "selecting the current endpoint adds zero moves");

    Plans other = trainingPlan();
    clearPlan(other, Role::Scout);
    check(other.scout.empty() && other.engineer.size() == 4 && other.runner.size() == 4,
          "Clear Plan empties only the selected robot");

    Plans undo = trainingPlan();
    check(removeLast(undo, Role::Engineer) && undo.engineer.size() == 3, "removeLast drops one command");

    Plans fixed = trainingPlan();
    Queues queues = buildQueues(fixed);
    check(queues.of(Role::Runner).size() == 4 && queues.of(Role::Engineer).size() == 4 &&
              queues.of(Role::Scout).size() == 1,
          "queues copy every list");
    check(queues.of(Role::Runner).front() && *queues.of(Role::Runner).front() == Cell{2, 1},
          "front of the Runner queue is the first command");
    queues.of(Role::Runner).pop_front();
    queues.of(Role::Engineer).pop_front();
    check(fixed.runner.size() == 4 && fixed.engineer.size() == 4, "consuming a queue leaves the editable plan untouched");
    Queues again = buildQueues(fixed);
    check(again.of(Role::Runner).size() == 4, "queues are rebuilt in full when starting again");
    bool fifo = true;
    for (std::size_t i = 0; i < fixed.engineer.size(); ++i) {
        const auto cmd = again.of(Role::Engineer).front();
        again.of(Role::Engineer).pop_front();
        if (cmd.has_value() != fixed.engineer[i].has_value()) fifo = false;
        if (cmd && fixed.engineer[i] && !(*cmd == *fixed.engineer[i])) fifo = false;
    }
    check(fifo, "commands leave the queue in first in first out order");

    return finishChecks();
}
