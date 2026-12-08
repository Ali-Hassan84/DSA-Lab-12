#include "ui/app.hpp"
#include <iostream>

namespace relay::ui {

namespace {

const Color inkColor = {40, 44, 52, 255};
const Color backgroundColor = {244, 242, 235, 255};

}

App::App() : sim_(trainingLevel()), view_(makeBoardView(trainingLevel())) {
    mapLabel_ = "Fixed training map";
}

void App::applyLevel(const Level& level, const std::string& label) {
    sim_ = Simulation(level);
    view_ = makeBoardView(level);
    planning_ = PlanningState{};
    playback_ = Playback{};
    mapLabel_ = label;
    shownTick_ = 0;
}

void App::loadFixed() {
    generated_.reset();
    banner_.clear();
    bannerIsError_ = false;
    applyLevel(trainingLevel(), "Fixed training map");
    planning_.message = "Fixed map loaded";
}

void App::generate(unsigned seed, bool forceReject) {
    GeneratedMission mission = generateMission(seed, forceReject);
    std::cout << mission.message << std::endl;
    if (!mission.ok) {
        generated_.reset();
        applyLevel(trainingLevel(), "Fixed training map");
        banner_ = mission.message;
        bannerIsError_ = true;
        planning_.message = "Generation failed, the fixed map is loaded and can run";
        return;
    }
    applyLevel(mission.level, "Generated map | Seed " + std::to_string(mission.seed) + " | Attempt " +
                                  std::to_string(mission.attempt));
    banner_ = "Winning replay delivers on tick " + std::to_string(mission.deliveryTick);
    bannerIsError_ = false;
    planning_.message = "Generated map loaded";
    generated_ = std::move(mission);
}

void App::loadSamplePlan() {
    if (sim_.started()) {
        planning_.message = "Reset before loading a plan";
        return;
    }
    if (generated_) {
        sim_.setPlans(generated_->plans);
        planning_.message = "Winning plan loaded";
    } else {
        sim_.setPlans(trainingPlan());
        planning_.message = "Sample plan loaded";
    }
}

void App::loadBrokenPlan() {
    if (sim_.started() || generated_) {
        planning_.message = "The broken plan is for the fixed map after Reset";
        return;
    }
    Plans plans = trainingPlan();
    plans.engineer = {Cell{1, 1}, Cell{1, 0}};
    sim_.setPlans(plans);
    planning_.message = "Broken plan loaded: Engineer has no waits";
}

void App::update(float dt) {
    playback_.update(sim_, dt);
}

void App::drawHeader() {
    DrawText("Core Relay", boardX, 18, 30, inkColor);
    DrawText(mapLabel_.c_str(), boardX, 58, 20, inkColor);
    if (!banner_.empty()) {
        DrawText(banner_.c_str(), boardX, 78, 16, bannerIsError_ ? Color{190, 30, 30, 255} : Color{30, 130, 50, 255});
    }
}

void App::render() {
    ClearBackground(backgroundColor);
    drawHeader();

    const LevelAction action = drawLevelControls(controls_, panelX, 64);
    if (action == LevelAction::LoadFixed) loadFixed();
    if (action == LevelAction::Generate) generate(seedFromText(controls_.seedText), controls_.forceReject);

    drawPlaybackButtons(sim_, playback_, panelX, 20);
    if (sim_.tick() != shownTick_) {
        shownTick_ = sim_.tick();
        planning_.message.clear();
        if (!sim_.blocked().empty()) {
            const BlockedMove& block = sim_.blocked().front();
            planning_.message = "Tick " + std::to_string(shownTick_) + ": " + block.actor + " blocked at " +
                                cellName(block.target) + " by " + block.reason + ". Reset to edit the plan";
        }
    }

    drawPlanButtons(sim_, planning_, panelX, 108);
    const bool canPreset = !sim_.started();
    if (drawButton(Rectangle{static_cast<float>(panelX + 268), 108, 138, 34},
                   generated_ ? "Winning Plan" : "Sample Plan", canPreset)) {
        loadSamplePlan();
    }
    if (drawButton(Rectangle{static_cast<float>(panelX + 414), 108, 146, 34}, "Broken Plan",
                   canPreset && !generated_)) {
        loadBrokenPlan();
    }

    handleBoardClick(sim_, view_, planning_);

    drawBoard(sim_, view_, planning_.selected);
    drawRoutes(sim_, view_, planning_);
    drawBlockedHighlights(sim_, view_);
    drawLegend(boardX, boardY + boardMax + 10);

    drawCommandRows(sim_, planning_, panelX, 156, panelWidth);
    drawStatus(sim_, playback_, panelX, 398);
    drawEvents(sim_, panelX, 548, 9);

    if (!planning_.message.empty()) {
        DrawText(planning_.message.c_str(), boardX, boardY + boardMax + 74, 18, inkColor);
    }
}

void App::frame() {
    update(GetFrameTime());
    BeginDrawing();
    render();
    EndDrawing();
}

}
