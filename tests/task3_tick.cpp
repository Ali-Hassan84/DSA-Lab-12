#include "check.hpp"
#include "trace.hpp"

#include "simulation.hpp"

using namespace relay;

int main() {
    std::cout << "Task 3: one tick at a time\n\n";

    Simulation sim(trainingLevel());
    sim.setPlans(trainingPlan());
    check(sim.tick() == 0 && sim.outcome() == Outcome::Planning, "a new simulation starts at tick 0 in planning");

    const ReplayResult result = runWithTrace(sim, true);
    check(result == ReplayResult::Delivered, "training plan delivers");
    check(sim.tick() == 4, "delivery happens on tick 4");
    check(sim.outcome() == Outcome::Delivered, "outcome is Delivered");
    check(sim.position(Role::Runner) == Cell{2, 4}, "Runner ends on E3");
    check(sim.position(Role::Engineer) == Cell{1, 0}, "Engineer returned to A2");
    check(sim.cartFrozen() && sim.cart() == Cell{3, 4}, "cart stays frozen on E4");
    check(!sim.gateOpen(), "gate is closed after the Engineer leaves");

    const std::size_t traceSize = sim.trace().size();
    check(sim.stepTick() == ReplayResult::Delivered && sim.tick() == 4 && sim.trace().size() == traceSize,
          "stepping after a win changes nothing");

    const std::vector<std::string> firstRun = sim.trace();
    sim.reset();
    check(sim.tick() == 0 && sim.outcome() == Outcome::Planning, "Reset returns to tick 0 and planning");
    check(sim.trace().empty() && sim.events().empty(), "Reset clears the run history");
    check(sim.position(Role::Runner) == Cell{2, 0} && sim.position(Role::Engineer) == Cell{1, 0} &&
              sim.position(Role::Scout) == Cell{3, 0} && sim.cart() == Cell{3, 4},
          "Reset restores the initial positions");
    check(sim.coreOnMap() && !sim.hasCore() && !sim.cartFrozen(), "Reset restores core and cart state");
    check(sim.plans().runner.size() == 4 && sim.plans().engineer.size() == 4, "Reset preserves the editable plans");

    runWithTrace(sim, false);
    check(sim.trace() == firstRun, "running again after Reset repeats the same trace");

    Simulation idle(trainingLevel());
    ReplayResult idleResult = ReplayResult::Running;
    int ticks = 0;
    while (idleResult == ReplayResult::Running) {
        idleResult = idle.stepTick();
        ++ticks;
    }
    check(idleResult == ReplayResult::Failed && ticks == tickLimit && idle.outcome() == Outcome::Failed,
          "an empty plan fails exactly after tick 12");
    check(idle.stepTick() == ReplayResult::Failed && idle.tick() == tickLimit, "no tick runs after the timeout");

    Simulation order(trainingLevel());
    Plans swap;
    swap.engineer = {Cell{1, 1}};
    swap.runner = {Cell{2, 1}, Cell{2, 2}};
    order.setPlans(swap);
    order.stepTick();
    order.stepTick();
    check(order.position(Role::Runner) == Cell{2, 2}, "Engineer acts before the Runner within a tick");

    return finishChecks();
}
