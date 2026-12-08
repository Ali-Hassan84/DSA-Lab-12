#include "simulation.hpp"

#include <cstdlib>
#include <utility>

namespace relay {

namespace {

std::string tickPrefix(int tick) {
    return "Tick " + std::to_string(tick) + " | ";
}

}

const char* outcomeName(Outcome outcome) {
    switch (outcome) {
        case Outcome::Planning: return "Planning";
        case Outcome::Running: return "In progress";
        case Outcome::Delivered: return "Delivered";
        case Outcome::Failed: return "Failed";
    }
    return "";
}

std::string commandText(const Plans::Command& command) {
    return command ? "Move " + cellName(*command) : "Wait";
}

Simulation::Simulation(Level level) : level_(std::move(level)) {
    restoreInitial();
}

void Simulation::setPlans(const Plans& plans) {
    plans_ = plans;
}

void Simulation::restoreInitial() {
    pos_[roleIndex(Role::Engineer)] = level_.engineer;
    pos_[roleIndex(Role::Scout)] = level_.scout;
    pos_[roleIndex(Role::Runner)] = level_.runner;
    cart_ = level_.cartParking;
    cartFrozen_ = false;
    hasCore_ = false;
    coreTaken_ = false;
    tick_ = 0;
    blocked_.clear();
    trace_.clear();
    lastTick_.clear();
    events_.clear();
}

void Simulation::start() {
    queues_ = buildQueues(plans_);
    restoreInitial();
    started_ = true;
    outcome_ = Outcome::Running;
}

void Simulation::reset() {
    restoreInitial();
    queues_ = Queues{};
    started_ = false;
    outcome_ = Outcome::Planning;
}

bool Simulation::gateOpen() const {
    return pos_[roleIndex(Role::Engineer)] == level_.plate;
}

std::string Simulation::blockReason(Cell from, Cell to) const {
    if (!inBounds(level_.terrain, to)) return "board edge";
    if (!isFloor(level_.terrain, to)) return "wall";
    if (std::abs(to.row - from.row) + std::abs(to.col - from.col) != 1) return "non adjacent target";
    if (to == level_.gate && !gateOpen()) return "closed gate";
    for (Role other : allRoles) {
        if (pos_[roleIndex(other)] == to) return roleName(other);
    }
    if (cart_ == to) return "the cart";
    return "";
}

bool Simulation::actRole(Role role) {
    auto& queue = queues_.of(role);
    Cell& at = pos_[roleIndex(role)];
    const std::string name = roleName(role);

    if (queue.empty()) {
        lastTick_.push_back("  " + name + ": queue empty, stays at " + cellName(at));
        return false;
    }

    const Plans::Command command = queue.front();
    if (!command) {
        queue.pop_front();
        lastTick_.push_back("  " + name + ": Wait, waits at " + cellName(at));
        return false;
    }

    const Cell target = *command;
    const std::string reason = blockReason(at, target);
    if (!reason.empty()) {
        blocked_.push_back({name, target, reason});
        lastTick_.push_back("  " + name + ": Move " + cellName(target) + " blocked by " + reason +
                            ", stays at " + cellName(at) + ", Move retained");
        events_.push_back(tickPrefix(tick_) + name + " at " + cellName(at) + " | " +
                          cellName(target) + " blocked by " + reason + " | Move retained");
        return false;
    }

    const Cell previous = at;
    at = target;
    queue.pop_front();
    std::string note = "moved to " + cellName(target);
    bool delivered = false;

    if (role == Role::Engineer) {
        if (target == level_.plate) {
            note += ", gate opens";
            events_.push_back(tickPrefix(tick_) + "Engineer on plate " + cellName(target) +
                              " | Gate opens");
        } else if (previous == level_.plate) {
            note += ", gate closes";
            events_.push_back(tickPrefix(tick_) + "Engineer leaves plate | Gate closes");
        }
    } else if (role == Role::Scout) {
        if (target == level_.switchTile && !cartFrozen_) {
            cartFrozen_ = true;
            note += ", cart frozen at " + cellName(cart_);
            events_.push_back(tickPrefix(tick_) + "Scout on switch " + cellName(target) +
                              " | Cart frozen at " + cellName(cart_));
        }
    } else {
        if (target == level_.core && !hasCore_) {
            hasCore_ = true;
            coreTaken_ = true;
            note += ", collects core";
            events_.push_back(tickPrefix(tick_) + "Runner collects core at " + cellName(target));
        }
        if (target == level_.exit && hasCore_) {
            note += ", delivers core";
            events_.push_back(tickPrefix(tick_) + "Runner delivers core at " + cellName(target) +
                              " | Mission complete");
            delivered = true;
        }
    }

    lastTick_.push_back("  " + name + ": Move " + cellName(target) + ", " + note);
    return delivered;
}

void Simulation::moveCart() {
    if (cartFrozen_) {
        lastTick_.push_back("  Cart: frozen at " + cellName(cart_));
        return;
    }
    const Cell target = (cart_ == level_.cartParking) ? level_.exit : level_.cartParking;
    for (Role role : allRoles) {
        if (pos_[roleIndex(role)] == target) {
            const std::string occupant = roleName(role);
            blocked_.push_back({"Cart", target, occupant});
            lastTick_.push_back("  Cart: " + cellName(target) + " blocked by " + occupant +
                                ", stays at " + cellName(cart_));
            events_.push_back(tickPrefix(tick_) + "Cart at " + cellName(cart_) + " | " +
                              cellName(target) + " blocked by " + occupant);
            return;
        }
    }
    cart_ = target;
    lastTick_.push_back("  Cart: moves to " + cellName(target));
}

std::string Simulation::stateText() const {
    std::string text;
    for (Role role : allRoles) {
        text += std::string(roleName(role)) + " " + cellName(position(role)) + ", ";
    }
    text += "Cart " + cellName(cart_);
    text += std::string(" | Gate ") + (gateOpen() ? "open" : "closed");
    text += std::string(" | Core ") + (hasCore_ ? (outcome_ == Outcome::Delivered ? "delivered" : "carried")
                                               : "on map");
    text += std::string(" | Cart ") + (cartFrozen_ ? "frozen" : "moving");
    return text;
}

void Simulation::finishTick(bool delivered) {
    if (delivered) {
        outcome_ = Outcome::Delivered;
    } else if (tick_ >= tickLimit) {
        outcome_ = Outcome::Failed;
        events_.push_back(tickPrefix(tick_) + "Time limit reached | Mission failed");
    }

    std::string positions;
    for (Role role : allRoles) {
        positions += std::string(1, roleName(role)[0]) + " " + cellName(position(role)) + ", ";
    }
    positions += "Cart " + cellName(cart_);
    events_.push_back(tickPrefix(tick_) + positions);

    lastTick_.push_back("  State: " + stateText());
    const char* result = outcome_ == Outcome::Delivered ? "DELIVERED"
                         : outcome_ == Outcome::Failed  ? "FAILED (tick limit)"
                                                        : "running";
    lastTick_.push_back(std::string("  Result: ") + result);
    for (const auto& line : lastTick_) trace_.push_back(line);
}

ReplayResult Simulation::stepTick() {
    if (outcome_ == Outcome::Delivered) return ReplayResult::Delivered;
    if (outcome_ == Outcome::Failed) return ReplayResult::Failed;
    if (!started_) start();

    ++tick_;
    blocked_.clear();
    lastTick_.clear();
    lastTick_.push_back("Tick " + std::to_string(tick_));

    bool delivered = false;
    for (Role role : allRoles) {
        if (actRole(role)) {
            delivered = true;
            break;
        }
    }
    if (delivered) {
        lastTick_.push_back("  Cart: not processed, run ended");
    } else {
        moveCart();
    }
    finishTick(delivered);

    if (outcome_ == Outcome::Delivered) return ReplayResult::Delivered;
    if (outcome_ == Outcome::Failed) return ReplayResult::Failed;
    return ReplayResult::Running;
}

std::string Simulation::nextCommand(Role role) const {
    if (started_) {
        const auto& queue = queues_.of(role);
        return queue.empty() ? "Idle" : commandText(queue.front());
    }
    const auto& list = planOf(plans_, role);
    return list.empty() ? "Idle" : commandText(list.front());
}

std::vector<Plans::Command> Simulation::remaining(Role role) const {
    if (started_) {
        const auto& queue = queues_.of(role);
        return std::vector<Plans::Command>(queue.begin(), queue.end());
    }
    return planOf(plans_, role);
}

int Simulation::executed(Role role) const {
    if (!started_) return 0;
    return static_cast<int>(planOf(plans_, role).size() - queues_.of(role).size());
}

std::string Simulation::boardText() const {
    const int rows = rowCount(level_);
    const int cols = colCount(level_);
    std::string text = "    ";
    for (int c = 0; c < cols; ++c) text += std::string(1, static_cast<char>('A' + c)) + " ";
    text += "\n";
    for (int r = 0; r < rows; ++r) {
        text += " " + std::to_string(r + 1) + "  ";
        for (int c = 0; c < cols; ++c) {
            const Cell cell{r, c};
            char ch = level_.terrain[r][c] == '#' ? '#' : '.';
            if (cell == level_.plate) ch = 'p';
            if (cell == level_.switchTile) ch = 's';
            if (cell == level_.exit) ch = 'x';
            if (cell == level_.core && !coreTaken_) ch = 'o';
            if (cell == level_.gate) ch = gateOpen() ? 'g' : 'G';
            if (cell == cart_) ch = 'T';
            if (cell == position(Role::Engineer)) ch = 'E';
            if (cell == position(Role::Scout)) ch = 'S';
            if (cell == position(Role::Runner)) ch = 'R';
            text += std::string(1, ch) + " ";
        }
        text += "\n";
    }
    return text;
}

}
