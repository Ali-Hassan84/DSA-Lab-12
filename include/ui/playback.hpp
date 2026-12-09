#pragma once

#include "ui/view.hpp"

namespace relay::ui {

inline constexpr float tickSeconds = 0.5f;

enum class Mode { Planning, Running, Paused, Finished };

const char* modeName(Mode mode);

class Playback {
public:
    Mode mode() const { return mode_; }
    void run(Simulation& sim);
    void pause();
    void step(Simulation& sim);
    void reset(Simulation& sim);
    void update(Simulation& sim, float dt);

private:
    void advance(Simulation& sim);

    Mode mode_ = Mode::Planning;
    float timer_ = 0.0f;
};

void printLastTick(const Simulation& sim);
void drawPlaybackButtons(Simulation& sim, Playback& playback, int x, int y);
void drawStatus(const Simulation& sim, const Playback& playback, int x, int y);
void drawEvents(const Simulation& sim, int x, int y, int lines);
void drawBlockedHighlights(const Simulation& sim, const BoardView& view);

}
