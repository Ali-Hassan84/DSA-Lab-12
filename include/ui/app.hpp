#pragma once

#include "generator.hpp"
#include "ui/planning_ui.hpp"
#include "ui/playback.hpp"
#include "ui/view.hpp"

#include <optional>
#include <string>

namespace relay::ui {

class App {
public:
    App();

    void update(float dt);
    void render();
    void frame();

    Simulation& sim() { return sim_; }
    Playback& playback() { return playback_; }
    PlanningState& planning() { return planning_; }
    LevelControls& controls() { return controls_; }

    void loadFixed();
    void generate(unsigned seed, bool forceReject);
    void loadSamplePlan();
    void loadBrokenPlan();

private:
    void applyLevel(const Level& level, const std::string& label);
    void drawHeader();

    Simulation sim_;
    BoardView view_;
    PlanningState planning_;
    Playback playback_;
    LevelControls controls_;
    std::optional<GeneratedMission> generated_;
    std::string mapLabel_;
    std::string banner_;
    bool bannerIsError_ = false;
    int shownTick_ = 0;
};

}
