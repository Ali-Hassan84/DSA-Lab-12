#pragma once

#include "planner.hpp"
#include "relay_support.hpp"

#include <array>
#include <string>
#include <vector>

namespace relay {

enum class Outcome { Planning, Running, Delivered, Failed };

struct BlockedMove {
    std::string actor;
    Cell target;
    std::string reason;
};

class Simulation {
public:
    explicit Simulation(Level level);

    const Level& level() const { return level_; }
    Plans& plans() { return plans_; }
    const Plans& plans() const { return plans_; }
    void setPlans(const Plans& plans);

    void start();
    void reset();
    ReplayResult stepTick();

    bool started() const { return started_; }
    int tick() const { return tick_; }
    Outcome outcome() const { return outcome_; }
    Cell position(Role role) const { return pos_[roleIndex(role)]; }
    Cell cart() const { return cart_; }
    bool cartFrozen() const { return cartFrozen_; }
    bool gateOpen() const;
    bool hasCore() const { return hasCore_; }
    bool coreOnMap() const { return !coreTaken_; }
    const Queues& queues() const { return queues_; }
    const std::vector<BlockedMove>& blocked() const { return blocked_; }
    const std::vector<std::string>& trace() const { return trace_; }
    const std::vector<std::string>& lastTickTrace() const { return lastTick_; }
    const std::vector<std::string>& events() const { return events_; }

    std::string nextCommand(Role role) const;
    std::vector<Plans::Command> remaining(Role role) const;
    int executed(Role role) const;
    std::string boardText() const;
    std::string stateText() const;

private:
    void restoreInitial();
    std::string blockReason(Cell from, Cell to) const;
    bool actRole(Role role);
    void moveCart();
    void finishTick(bool delivered);

    Level level_;
    Plans plans_;
    Queues queues_;
    std::array<Cell, 3> pos_;
    Cell cart_;
    bool cartFrozen_ = false;
    bool hasCore_ = false;
    bool coreTaken_ = false;
    bool started_ = false;
    int tick_ = 0;
    Outcome outcome_ = Outcome::Planning;
    std::vector<BlockedMove> blocked_;
    std::vector<std::string> trace_;
    std::vector<std::string> lastTick_;
    std::vector<std::string> events_;
};

const char* outcomeName(Outcome outcome);
std::string commandText(const Plans::Command& command);

}
