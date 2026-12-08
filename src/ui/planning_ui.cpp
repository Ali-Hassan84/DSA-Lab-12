#include "ui/planning_ui.hpp"

#include <algorithm>

namespace relay::ui {

namespace {

constexpr int rowHeight = 64;
constexpr int rowGap = 4;
constexpr int chipWidth = 40;
constexpr int chipHeight = 24;
constexpr int chipGap = 4;
const Color inkColor = {40, 44, 52, 255};

}

void handleBoardClick(Simulation& sim, const BoardView& view, PlanningState& state) {
    const bool leftClick = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    const bool rightClick = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
    if (!leftClick && !rightClick) return;
    const std::optional<Cell> clicked = cellFromMouse(view, sim.level(), GetMousePosition());
    if (!clicked) return;

    if (leftClick) {
        for (Role role : allRoles) {
            const bool alreadyChosen = state.selected && *state.selected == role;
            if (sim.position(role) == *clicked && !alreadyChosen) {
                state.selected = role;
                state.message = std::string("Selected ") + roleName(role);
                return;
            }
        }
    }

    if (!state.selected) {
        state.message = "Click a robot first, then click a destination";
        return;
    }
    if (sim.started()) {
        state.message = "Plans are locked during a run. Press Reset to edit";
        return;
    }
    const PlanEdit edit = appendRoute(sim.level(), sim.plans(), *state.selected, *clicked);
    state.message = edit.message;
    if (edit.ok && edit.moves == 0) {
        state.message = std::string(roleName(*state.selected)) + " is already planned to end at " + cellName(*clicked);
    }
}

void drawRoutes(const Simulation& sim, const BoardView& view, const PlanningState& state) {
    for (Role role : allRoles) {
        const bool chosen = state.selected && *state.selected == role;
        const Color base = roleColor(role);
        const Color line = chosen ? base : Fade(base, 0.55f);
        const float offset = (roleIndex(role) - 1) * 5.0f;
        Cell previous = sim.position(role);
        int number = 0;
        for (const auto& command : sim.remaining(role)) {
            if (!command) continue;
            Vector2 from = cellCenter(view, previous);
            Vector2 to = cellCenter(view, *command);
            from.x += offset;
            from.y += offset;
            to.x += offset;
            to.y += offset;
            DrawLineEx(from, to, chosen ? 5.0f : 3.0f, line);
            ++number;
            if (chosen) {
                DrawCircleV(to, 11, base);
                const std::string label = std::to_string(number);
                DrawText(label.c_str(), static_cast<int>(to.x) - MeasureText(label.c_str(), 14) / 2,
                         static_cast<int>(to.y) - 7, 14, WHITE);
            } else {
                DrawCircleV(to, 4, line);
            }
            previous = *command;
        }
    }
}

void drawCommandRows(Simulation& sim, PlanningState& state, int x, int y, int width) {
    DrawText("Command queues (outlined chip is next, W is Wait)", x, y, 18, inkColor);
    for (int i = 0; i < 3; ++i) {
        const Role role = allRoles[i];
        const bool chosen = state.selected && *state.selected == role;
        const Rectangle row = {static_cast<float>(x), static_cast<float>(y + 26 + i * (rowHeight + rowGap)),
                               static_cast<float>(width), static_cast<float>(rowHeight)};
        DrawRectangleRec(row, WHITE);
        DrawRectangleLinesEx(row, chosen ? 3 : 1, chosen ? inkColor : GRAY);

        const Rectangle tag = {row.x + 4, row.y + 4, 88, row.height - 8};
        if (drawButton(tag, roleName(role), true, chosen)) {
            state.selected = role;
            state.message = std::string("Selected ") + roleName(role);
        }

        const auto& list = planOf(sim.plans(), role);
        const int done = sim.executed(role);
        const int perLine = (width - 104) / (chipWidth + chipGap);
        const int capacity = perLine * 2;
        for (int k = 0; k < static_cast<int>(list.size()); ++k) {
            if (k >= capacity) {
                const std::string more = "+" + std::to_string(static_cast<int>(list.size()) - capacity);
                DrawText(more.c_str(), static_cast<int>(row.x) + width - 40, static_cast<int>(row.y) + rowHeight - 22, 16,
                         inkColor);
                break;
            }
            const int line = k / perLine;
            const int column = k % perLine;
            const Rectangle chip = {row.x + 100 + column * (chipWidth + chipGap), row.y + 6 + line * (chipHeight + 6),
                                    static_cast<float>(chipWidth), static_cast<float>(chipHeight)};
            const bool consumed = k < done;
            const bool next = k == done;
            DrawRectangleRec(chip, consumed ? Color{214, 214, 214, 255} : Color{250, 246, 232, 255});
            DrawRectangleLinesEx(chip, next ? 3 : 1, next ? roleColor(role) : Color{150, 150, 150, 255});
            const std::string text = list[k] ? cellName(*list[k]) : "W";
            drawFitted(text, chip, 16, consumed ? Color{130, 130, 130, 255} : inkColor, 0.12f);
        }
    }
}

void drawPlanButtons(Simulation& sim, PlanningState& state, int x, int y) {
    const bool editable = state.selected.has_value() && !sim.started();
    if (drawButton(Rectangle{static_cast<float>(x), static_cast<float>(y), 70, 34}, "Wait", editable)) {
        appendWait(sim.plans(), *state.selected);
        state.message = std::string(roleName(*state.selected)) + ": added one Wait";
    }
    if (drawButton(Rectangle{static_cast<float>(x + 78), static_cast<float>(y), 70, 34}, "Undo", editable)) {
        const bool removed = removeLast(sim.plans(), *state.selected);
        state.message = removed ? std::string(roleName(*state.selected)) + ": removed the last command"
                                : std::string(roleName(*state.selected)) + " has no commands";
    }
    if (drawButton(Rectangle{static_cast<float>(x + 156), static_cast<float>(y), 104, 34}, "Clear Plan", editable)) {
        clearPlan(sim.plans(), *state.selected);
        state.message = std::string(roleName(*state.selected)) + ": plan cleared";
    }
}

}
