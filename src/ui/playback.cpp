#include "ui/playback.hpp"

#include <algorithm>
#include <iostream>

namespace relay::ui {

namespace {

const Color inkColor = {40, 44, 52, 255};

std::string coreText(const Simulation& sim) {
    if (sim.outcome() == Outcome::Delivered) return "delivered";
    if (sim.hasCore()) return "carried by Runner";
    return "on the map";
}

}

const char* modeName(Mode mode) {
    switch (mode) {
        case Mode::Planning: return "Planning";
        case Mode::Running: return "Running";
        case Mode::Paused: return "Paused";
        case Mode::Finished: return "Finished";
    }
    return "";
}

void printLastTick(const Simulation& sim) {
    for (const auto& line : sim.lastTickTrace()) std::cout << line << "\n";
    std::cout.flush();
}

void Playback::advance(Simulation& sim) {
    const ReplayResult result = sim.stepTick();
    printLastTick(sim);
    if (result != ReplayResult::Running) mode_ = Mode::Finished;
}

void Playback::run(Simulation& sim) {
    if (mode_ == Mode::Finished || mode_ == Mode::Running) return;
    if (!sim.started()) sim.start();
    mode_ = Mode::Running;
}

void Playback::pause() {
    if (mode_ == Mode::Running) mode_ = Mode::Paused;
}

void Playback::step(Simulation& sim) {
    if (mode_ != Mode::Planning && mode_ != Mode::Paused) return;
    advance(sim);
    if (mode_ != Mode::Finished) mode_ = Mode::Paused;
}

void Playback::reset(Simulation& sim) {
    sim.reset();
    mode_ = Mode::Planning;
    timer_ = 0.0f;
}

void Playback::update(Simulation& sim, float dt) {
    if (mode_ != Mode::Running) return;
    timer_ += dt;
    while (timer_ >= tickSeconds && mode_ == Mode::Running) {
        advance(sim);
        timer_ -= tickSeconds;
    }
}

void drawPlaybackButtons(Simulation& sim, Playback& playback, int x, int y) {
    const Mode mode = playback.mode();
    const float w = 130;
    if (drawButton(Rectangle{static_cast<float>(x), static_cast<float>(y), w, 36},
                   mode == Mode::Paused ? "Resume" : "Run", mode == Mode::Planning || mode == Mode::Paused)) {
        playback.run(sim);
    }
    if (drawButton(Rectangle{static_cast<float>(x + 142), static_cast<float>(y), w, 36}, "Pause", mode == Mode::Running)) {
        playback.pause();
    }
    if (drawButton(Rectangle{static_cast<float>(x + 284), static_cast<float>(y), w, 36}, "Step",
                   mode == Mode::Planning || mode == Mode::Paused)) {
        playback.step(sim);
    }
    if (drawButton(Rectangle{static_cast<float>(x + 426), static_cast<float>(y), w, 36}, "Reset")) {
        playback.reset(sim);
    }
}

void drawStatus(const Simulation& sim, const Playback& playback, int x, int y) {
    const std::string head = "Tick " + std::to_string(sim.tick()) + " / " + std::to_string(tickLimit) +
                             "     Mode: " + modeName(playback.mode());
    DrawText(head.c_str(), x, y, 24, inkColor);

    Color outcomeColor = inkColor;
    if (sim.outcome() == Outcome::Delivered) outcomeColor = Color{30, 130, 50, 255};
    if (sim.outcome() == Outcome::Failed) outcomeColor = Color{190, 30, 30, 255};
    std::string outcome = std::string("Outcome: ") + outcomeName(sim.outcome());
    if (sim.outcome() == Outcome::Failed) outcome += " (time limit reached)";
    DrawText(outcome.c_str(), x, y + 32, 20, outcomeColor);

    const std::string state = std::string("Gate: ") + (sim.gateOpen() ? "OPEN" : "CLOSED") +
                              "   Cart: " + (sim.cartFrozen() ? "FROZEN" : "MOVING") + " at " + cellName(sim.cart()) +
                              "   Core: " + coreText(sim);
    DrawText(state.c_str(), x, y + 58, 18, inkColor);

    int line = 0;
    for (Role role : allRoles) {
        const std::string next = std::string("Next ") + roleName(role) + ": " + sim.nextCommand(role);
        DrawText(next.c_str(), x, y + 84 + line * 20, 18, roleColor(role));
        ++line;
    }
}

void drawEvents(const Simulation& sim, int x, int y, int lines) {
    DrawText("Recent events", x, y, 18, inkColor);
    const auto& events = sim.events();
    const int total = static_cast<int>(events.size());
    const int first = std::max(0, total - lines);
    int row = 0;
    for (int i = first; i < total; ++i) {
        const std::string& text = events[i];
        Color color = Color{90, 90, 96, 255};
        if (text.find("blocked") != std::string::npos) color = Color{190, 30, 30, 255};
        else if (text.find("delivers") != std::string::npos) color = Color{30, 130, 50, 255};
        else if (text.find("failed") != std::string::npos) color = Color{190, 30, 30, 255};
        else if (text.find("opens") != std::string::npos || text.find("closes") != std::string::npos ||
                 text.find("frozen") != std::string::npos || text.find("collects") != std::string::npos) {
            color = inkColor;
        }
        DrawText(text.c_str(), x, y + 24 + row * 18, 15, color);
        ++row;
    }
}

void drawBlockedHighlights(const Simulation& sim, const BoardView& view) {
    for (const BlockedMove& block : sim.blocked()) {
        if (!inBounds(sim.level().terrain, block.target)) continue;
        const Rectangle rect = cellRect(view, block.target);
        DrawRectangleLinesEx(Rectangle{rect.x + 2, rect.y + 2, rect.width - 4, rect.height - 4}, 5,
                             Color{230, 20, 20, 255});
        const std::string text = block.actor + " blocked: " + block.reason;
        const int size = std::max(10, view.tileSize / 9);
        int width = MeasureText(text.c_str(), size);
        const int boxX = std::clamp(static_cast<int>(rect.x + rect.width / 2) - width / 2 - 3, view.originX,
                                    view.originX + 560 - width - 6);
        const int boxY = static_cast<int>(rect.y) + 14;
        DrawRectangle(boxX, boxY, width + 6, size + 4, Color{230, 20, 20, 255});
        DrawText(text.c_str(), boxX + 3, boxY + 2, size, WHITE);
    }
}

}
