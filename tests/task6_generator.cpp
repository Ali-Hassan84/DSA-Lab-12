#include "check.hpp"
#include "trace.hpp"

#include "generator.hpp"
#include "pathfinding.hpp"

#include <map>

using namespace relay;

int main() {
    std::cout << "Task 6: objectives and winning replay\n\n";

    const unsigned seed = 2026;
    const GeneratedMission mission = generateMission(seed);
    check(mission.ok, "seed 2026 generates a mission");
    std::cout << "Seed " << mission.seed << ", accepted attempt " << mission.attempt << ", delivery tick "
              << mission.deliveryTick << "\n";
    std::cout << "Maze checks: rooms " << mission.mazeRooms << ", passages " << mission.mazePassages
              << ", reachable floor tiles " << mission.mazeReachable << ", Runner route moves " << mission.routeMoves << "\n";
    for (const auto& line : mission.rejections) std::cout << "  rejected: " << line << "\n";

    if (mission.ok) {
        const Level& level = mission.level;
        Simulation sim(level);
        sim.setPlans(mission.plans);
        std::cout << "\nGenerated board\n" << sim.boardText() << "\n";
        std::cout << "Runner " << cellName(level.runner) << ", gate " << cellName(level.gate) << ", core "
                  << cellName(level.core) << ", exit " << cellName(level.exit) << ", cart parking "
                  << cellName(level.cartParking) << "\n";
        std::cout << "Engineer " << cellName(level.engineer) << ", plate " << cellName(level.plate) << ", Scout "
                  << cellName(level.scout) << ", switch " << cellName(level.switchTile) << "\n\n";

        check(mission.mazeRooms == 9 && mission.mazePassages == 8 && mission.mazeReachable == 17,
              "accepted maze has 9 rooms, 8 passages and 17 reachable floor tiles");
        check(mission.routeMoves >= 4, "route has at least four moves");
        check(!findPath(level.terrain, level.runner, level.core, level.gate).has_value(),
              "core is unreachable with the gate blocked");
        check(findPath(level.terrain, level.runner, level.core).has_value(), "core is reachable with the gate open");
        const auto engineerRoute = findPath(level.terrain, level.engineer, level.plate, level.gate);
        const auto scoutRoute = findPath(level.terrain, level.scout, level.switchTile, level.gate);
        check(engineerRoute.has_value() && scoutRoute.has_value(), "both support robots reach their objectives with the gate closed");

        std::vector<Cell> spots = {level.engineer, level.plate, level.scout, level.switchTile};
        bool distinct = true;
        for (std::size_t i = 0; i < spots.size(); ++i) {
            for (std::size_t j = i + 1; j < spots.size(); ++j) {
                if (spots[i] == spots[j]) distinct = false;
            }
        }
        check(distinct, "Engineer, plate, Scout and switch are four distinct positions");

        const auto walkToCore = findPath(level.terrain, level.runner, level.core);
        const auto walkToGate = findPath(level.terrain, level.runner, level.gate);
        check(walkToCore && walkToGate && walkToCore->size() == walkToGate->size() + 1,
              "the core sits one step after the gate on the route");
        check(!(level.cartParking == level.exit) && findPath(level.terrain, level.exit, level.cartParking)->size() == 1,
              "the cart parking tile is the dead end next to the exit");

        const ReplayResult result = runWithTrace(sim, false);
        check(result == ReplayResult::Delivered && sim.tick() == mission.deliveryTick,
              "replaying the stored plan delivers on the reported tick");
        std::cout << "\nReplay events:\n";
        for (const auto& event : sim.events()) std::cout << "  " << event << "\n";
        sim.reset();
        runWithTrace(sim, false);
        check(sim.outcome() == Outcome::Delivered && sim.tick() == mission.deliveryTick,
              "Reset and replay reproduces the outcome");

        const GeneratedMission again = generateMission(seed);
        check(again.ok && again.attempt == mission.attempt && sameLayout(again.level, mission.level) &&
                  samePlans(again.plans, mission.plans),
              "generating twice with the same seed gives an identical layout, plan and attempt number");
    }

    std::cout << "\nForced rejection\n";
    const GeneratedMission forced = generateMission(seed, true);
    check(!forced.ok, "forcing rejection makes generation fail");
    check(forced.attempt == maxGenerationAttempts && forced.rejections.size() == 100,
          "exactly 100 attempts are used before giving up");
    std::cout << forced.message << "\n";
    Simulation fixed(trainingLevel());
    fixed.setPlans(trainingPlan());
    check(runWithTrace(fixed, false) == ReplayResult::Delivered, "the fixed map still runs after a failed generation");

    std::cout << "\nSeed survey, seeds 1 to 500\n";
    int accepted = 0;
    int failed = 0;
    int worst = 0;
    std::map<int, int> byAttempt;
    bool allReplay = true;
    for (unsigned s = 1; s <= 500; ++s) {
        const GeneratedMission m = generateMission(s);
        if (!m.ok) {
            ++failed;
            continue;
        }
        ++accepted;
        ++byAttempt[m.attempt];
        if (m.attempt > worst) worst = m.attempt;
        Simulation sim(m.level);
        sim.setPlans(m.plans);
        ReplayResult r = ReplayResult::Running;
        while (r == ReplayResult::Running) r = sim.stepTick();
        if (r != ReplayResult::Delivered || sim.tick() != m.deliveryTick) allReplay = false;
    }
    std::cout << "accepted " << accepted << ", failed " << failed << ", highest accepted attempt " << worst << "\n";
    for (const auto& entry : byAttempt) {
        std::cout << "  accepted on attempt " << entry.first << ": " << entry.second << " seeds\n";
    }
    check(failed == 0, "all 500 seeds generate a mission within 100 attempts");
    check(allReplay, "every generated mission is a verified win");

    return finishChecks();
}
