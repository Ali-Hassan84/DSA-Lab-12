#pragma once

#include "ui/view.hpp"

#include <optional>
#include <string>

namespace relay::ui {

struct PlanningState {
    std::optional<Role> selected;
    std::string message;
};

void handleBoardClick(Simulation& sim, const BoardView& view, PlanningState& state);
void drawRoutes(const Simulation& sim, const BoardView& view, const PlanningState& state);
void drawCommandRows(Simulation& sim, PlanningState& state, int x, int y, int width);
void drawPlanButtons(Simulation& sim, PlanningState& state, int x, int y);

}
