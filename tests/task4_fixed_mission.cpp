#include "check.hpp"
#include "trace.hpp"

#include "simulation.hpp"

using namespace relay;

namespace {

Plans brokenPlan() {
    Plans plans = trainingPlan();
    plans.engineer = {Cell{1, 1}, Cell{1, 0}};
    return plans;
}

struct Run {
    ReplayResult result;
    int tick;
    Simulation sim;
};

Run execute(const Plans& plans) {
    Simulation sim(trainingLevel());
    sim.setPlans(plans);
    ReplayResult result = ReplayResult::Running;
    while (result == ReplayResult::Running) result = sim.stepTick();
    const int tick = sim.tick();
    return {result, tick, sim};
}

std::string engineerText(const std::vector<Plans::Command>& list) {
    std::string text;
    for (std::size_t i = 0; i < list.size(); ++i) {
        if (i > 0) text += ", ";
        text += list[i] ? cellName(*list[i]) : "Wait";
    }
    return text;
}

void expectTick(Simulation& sim, int tick, Cell engineer, Cell scout, Cell cart, Cell runner,
                const std::string& label) {
    sim.stepTick();
    check(sim.tick() == tick && sim.position(Role::Engineer) == engineer &&
              sim.position(Role::Scout) == scout && sim.cart() == cart &&
              sim.position(Role::Runner) == runner,
          label);
}

}

int main() {
    std::cout << "Task 4: fixed mission traces\n";
    std::cout << "Board legend: # wall, . floor, p plate, s switch, x exit, o core, G closed gate, g open gate, T cart, E Engineer, S Scout, R Runner\n\n";

    std::cout << "=== Successful plan ===\n";
    std::cout << "Engineer: B2, Wait, Wait, A2 | Scout: B4 | Runner: B3, C3, D3, E3\n\n";
    {
        Simulation sim(trainingLevel());
        sim.setPlans(trainingPlan());
        std::cout << "Predicted positions after each tick (Engineer, Scout, Cart, Runner):\n";
        std::cout << "  1: B2, B4, E4, B3\n  2: B2, B4, E4, C3\n  3: B2, B4, E4, D3\n  4: A2, B4, E4, E3\n\n";
        Simulation check1(trainingLevel());
        check1.setPlans(trainingPlan());
        expectTick(check1, 1, Cell{1, 1}, Cell{3, 1}, Cell{3, 4}, Cell{2, 1}, "tick 1 matches the prediction");
        expectTick(check1, 2, Cell{1, 1}, Cell{3, 1}, Cell{3, 4}, Cell{2, 2}, "tick 2 matches the prediction");
        expectTick(check1, 3, Cell{1, 1}, Cell{3, 1}, Cell{3, 4}, Cell{2, 3}, "tick 3 matches the prediction");
        expectTick(check1, 4, Cell{1, 0}, Cell{3, 1}, Cell{3, 4}, Cell{2, 4}, "tick 4 matches the prediction");
        check(check1.outcome() == Outcome::Delivered, "successful plan delivers on tick 4");
        std::cout << "\nObserved console trace:\n";
        runWithTrace(sim, true);
    }

    std::cout << "\n=== Failed plan: both Engineer waits removed ===\n";
    std::cout << "Engineer: B2, A2 | Scout: B4 | Runner: B3, C3, D3, E3\n";
    std::cout << "Prediction: tick 1 is clean. On tick 2 the Engineer acts first and steps to A2, so the gate closes before the Runner acts.\n";
    std::cout << "The Runner at B3 is blocked on C3 by the closed gate. Move C3 stays at the front of the Runner queue.\n\n";
    {
        Simulation sim(trainingLevel());
        sim.setPlans(brokenPlan());
        sim.stepTick();
        check(sim.blocked().empty(), "tick 1 has no blocked move");
        sim.stepTick();
        check(sim.blocked().size() == 1, "tick 2 has exactly one blocked move");
        if (sim.blocked().size() == 1) {
            const auto& block = sim.blocked()[0];
            check(block.actor == "Runner" && block.target == Cell{2, 2} && block.reason == "closed gate",
                  "first blocked move is the Runner entering C3 on a closed gate");
        }
        const auto& front = sim.queues().of(Role::Runner).front();
        check(front && *front == Cell{2, 2} && sim.queues().of(Role::Runner).size() == 3,
              "Move C3 remains at the front of the Runner queue");
        sim.reset();
        std::cout << "\nObserved console trace:\n";
        const ReplayResult result = runWithTrace(sim, true);
        check(result == ReplayResult::Failed && sim.tick() == tickLimit, "the failed plan times out after tick 12");
        check(sim.position(Role::Runner) == Cell{2, 1}, "Runner never leaves B3");
    }

    std::cout << "\n=== Fewest Engineer waits ===\n";
    std::cout << "Every placement of 0, 1 and 2 Engineer waits around the commands B2 and A2:\n";
    int minimumWaits = -1;
    for (int waits = 0; waits <= 2; ++waits) {
        for (int c0 = 0; c0 <= waits; ++c0) {
            for (int c1 = 0; c0 + c1 <= waits; ++c1) {
                const int c2 = waits - c0 - c1;
                std::vector<Plans::Command> list;
                for (int i = 0; i < c0; ++i) list.push_back(std::nullopt);
                list.push_back(Cell{1, 1});
                for (int i = 0; i < c1; ++i) list.push_back(std::nullopt);
                list.push_back(Cell{1, 0});
                for (int i = 0; i < c2; ++i) list.push_back(std::nullopt);
                Plans plans = trainingPlan();
                plans.engineer = list;
                const Run run = execute(plans);
                const bool won = run.result == ReplayResult::Delivered;
                std::cout << "  waits=" << waits << "  [" << engineerText(list) << "]  -> "
                          << (won ? "delivered on tick " + std::to_string(run.tick) : std::string("failed")) << "\n";
                if (won && minimumWaits < 0) minimumWaits = waits;
            }
        }
    }
    check(minimumWaits == 1, "the fewest Engineer waits that restore success is 1");

    {
        Plans repaired = trainingPlan();
        repaired.engineer = {Cell{1, 1}, std::nullopt, Cell{1, 0}};
        Simulation sim(trainingLevel());
        sim.setPlans(repaired);
        std::cout << "\nRepaired plan: Engineer B2, Wait, A2\nObserved console trace:\n";
        const ReplayResult result = runWithTrace(sim, true);
        check(result == ReplayResult::Delivered && sim.tick() == 4, "repaired plan with one wait delivers on tick 4");
        const Run none = execute(brokenPlan());
        check(none.result == ReplayResult::Failed, "zero waits fails");
        std::cout << "\nWhy zero waits fails: the Engineer is processed first each tick. With no wait it leaves the plate on tick 2 and the gate closes before the Runner tries to enter C3.\n";
        std::cout << "Why one wait is enough: the wait keeps the Engineer on the plate through tick 2, the Runner enters the gate that tick, and a robot already inside a closed gate may leave, so the Engineer can go on tick 3.\n";
    }

    std::cout << "\n=== Additional checks ===\n";
    {
        Plans plans = trainingPlan();
        plans.scout.clear();
        Simulation sim(trainingLevel());
        sim.setPlans(plans);
        std::cout << "Clear the Scout plan\n";
        const ReplayResult result = runWithTrace(sim, false);
        bool blockedTick4 = false;
        for (const auto& line : sim.trace()) {
            if (line.find("Runner: Move E3 blocked by the cart") != std::string::npos) blockedTick4 = true;
        }
        check(blockedTick4, "the moving cart blocks E3 and the Runner retries");
        check(result == ReplayResult::Delivered && sim.tick() == 5, "the Runner wins on tick 5");
        std::cout << "Events:\n";
        for (const auto& event : sim.events()) std::cout << "  " << event << "\n";
    }
    {
        Plans plans = trainingPlan();
        plans.scout.insert(plans.scout.begin(), std::nullopt);
        Simulation sim(trainingLevel());
        sim.setPlans(plans);
        std::cout << "\nDelay the Scout by one tick\n";
        const ReplayResult result = runWithTrace(sim, false);
        check(sim.cartFrozen() && sim.cart() == Cell{2, 4}, "the switch freezes the cart on E3");
        check(result == ReplayResult::Failed && sim.tick() == tickLimit, "the Runner cannot deliver before the deadline");
    }
    {
        Plans plans = trainingPlan();
        const Plans before = plans;
        const Level level = trainingLevel();
        const PlanEdit edit = appendRoute(level, plans, Role::Runner, Cell{1, 2});
        std::cout << "\nAppend waypoint C2: " << edit.message << "\n";
        bool intact = plans.runner.size() == before.runner.size() && plans.engineer.size() == before.engineer.size() &&
                      plans.scout.size() == before.scout.size();
        check(!edit.ok && intact, "the wall destination is rejected and existing commands stay intact");
    }
    {
        Simulation sim(trainingLevel());
        sim.setPlans(trainingPlan());
        runWithTrace(sim, false);
        const std::vector<std::string> first = sim.events();
        const Outcome firstOutcome = sim.outcome();
        const int firstTick = sim.tick();
        sim.reset();
        std::cout << "\nReset and repeat\n";
        runWithTrace(sim, false);
        check(sim.events() == first && sim.outcome() == firstOutcome && sim.tick() == firstTick,
              "both runs produce the same sequence of events and outcome");
    }

    return finishChecks();
}
