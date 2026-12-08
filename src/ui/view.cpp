#include "ui/view.hpp"

#include "pathfinding.hpp"

#include <algorithm>

namespace relay::ui {

namespace {

const Color wallColor = {58, 62, 72, 255};
const Color floorColor = {234, 230, 216, 255};
const Color plateColor = {244, 212, 96, 255};
const Color switchColor = {108, 170, 236, 255};
const Color exitColor = {108, 198, 120, 255};
const Color gateClosedColor = {176, 48, 48, 255};
const Color gateOpenColor = {198, 232, 198, 255};
const Color cartColor = {124, 88, 52, 255};
const Color inkColor = {40, 44, 52, 255};

Rectangle inset(Rectangle rect, float amount) {
    return {rect.x + amount, rect.y + amount, rect.width - 2 * amount, rect.height - 2 * amount};
}

void drawTag(Rectangle rect, Color fill, const std::string& label, int fontSize) {
    DrawRectangleRec(inset(rect, rect.width * 0.1f), fill);
    drawFitted(label, rect, fontSize, inkColor, 0.78f);
}

}

void drawFitted(const std::string& text, Rectangle rect, int preferred, Color color, float yFraction) {
    int size = preferred;
    while (size > 8 && MeasureText(text.c_str(), size) > static_cast<int>(rect.width) - 8) --size;
    const int width = MeasureText(text.c_str(), size);
    DrawText(text.c_str(), static_cast<int>(rect.x) + (static_cast<int>(rect.width) - width) / 2,
             static_cast<int>(rect.y + rect.height * yFraction), size, color);
}

BoardView makeBoardView(const Level& level) {
    const int rows = std::max(1, rowCount(level));
    const int cols = std::max(1, colCount(level));
    return {boardX, boardY, std::min(boardMax / cols, boardMax / rows)};
}

Rectangle cellRect(const BoardView& view, Cell cell) {
    return {static_cast<float>(view.originX + cell.col * view.tileSize),
            static_cast<float>(view.originY + cell.row * view.tileSize),
            static_cast<float>(view.tileSize), static_cast<float>(view.tileSize)};
}

Vector2 cellCenter(const BoardView& view, Cell cell) {
    const Rectangle rect = cellRect(view, cell);
    return {rect.x + rect.width / 2, rect.y + rect.height / 2};
}

std::optional<Cell> cellFromMouse(const BoardView& view, const Level& level, Vector2 mouse) {
    const int width = colCount(level) * view.tileSize;
    const int height = rowCount(level) * view.tileSize;
    if (mouse.x < view.originX || mouse.y < view.originY) return std::nullopt;
    if (mouse.x >= view.originX + width || mouse.y >= view.originY + height) return std::nullopt;
    const int col = static_cast<int>((mouse.x - view.originX) / view.tileSize);
    const int row = static_cast<int>((mouse.y - view.originY) / view.tileSize);
    return Cell{row, col};
}

Color roleColor(Role role) {
    switch (role) {
        case Role::Engineer: return Color{40, 100, 220, 255};
        case Role::Scout: return Color{130, 60, 200, 255};
        default: return Color{232, 112, 20, 255};
    }
}

void drawBoard(const Simulation& sim, const BoardView& view, std::optional<Role> selected) {
    const Level& level = sim.level();
    const int rows = rowCount(level);
    const int cols = colCount(level);
    const int tile = view.tileSize;
    const int labelSize = std::max(10, tile / 8);

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < cols; ++c) {
            const Cell cell{r, c};
            const Rectangle rect = cellRect(view, cell);
            const bool wall = level.terrain[r][c] == '#';
            DrawRectangleRec(rect, wall ? wallColor : floorColor);
            DrawRectangleLinesEx(rect, 1, Color{140, 140, 148, 255});
            DrawText(cellName(cell).c_str(), static_cast<int>(rect.x) + 4, static_cast<int>(rect.y) + 3, 10,
                     wall ? Color{150, 154, 166, 255} : Color{120, 120, 120, 255});
        }
    }

    DrawRectangleLinesEx(Rectangle{static_cast<float>(view.originX), static_cast<float>(view.originY),
                                   static_cast<float>(cols * tile), static_cast<float>(rows * tile)},
                         3, inkColor);

    drawTag(cellRect(view, level.plate), sim.gateOpen() ? Color{200, 160, 30, 255} : plateColor,
            sim.gateOpen() ? "PLATE ON" : "PLATE", labelSize);
    drawTag(cellRect(view, level.switchTile), switchColor, sim.cartFrozen() ? "SWITCH USED" : "SWITCH", labelSize);
    drawTag(cellRect(view, level.exit), exitColor, "EXIT", labelSize);

    const Rectangle parking = cellRect(view, level.cartParking);
    DrawRectangleLinesEx(inset(parking, tile * 0.1f), 2, Color{124, 88, 52, 255});
    drawFitted("PARK", parking, labelSize, cartColor, 0.78f);

    const Rectangle gate = cellRect(view, level.gate);
    if (sim.gateOpen()) {
        DrawRectangleRec(inset(gate, tile * 0.06f), gateOpenColor);
        DrawRectangleLinesEx(inset(gate, tile * 0.06f), 4, Color{40, 150, 60, 255});
        drawFitted("GATE OPEN", gate, labelSize, inkColor, 0.78f);
    } else {
        DrawRectangleRec(inset(gate, tile * 0.06f), gateClosedColor);
        for (int i = 1; i <= 3; ++i) {
            DrawRectangle(static_cast<int>(gate.x) + i * tile / 4 - 3, static_cast<int>(gate.y) + tile / 8, 6,
                          tile - tile / 4, Color{70, 20, 20, 255});
        }
        drawFitted("GATE CLOSED", gate, labelSize, WHITE, 0.78f);
    }

    if (sim.coreOnMap()) {
        const Vector2 center = cellCenter(view, level.core);
        DrawPoly(center, 4, tile * 0.22f, 0.0f, GOLD);
        DrawPolyLines(center, 4, tile * 0.22f, 0.0f, Color{120, 80, 0, 255});
        drawFitted("CORE", cellRect(view, level.core), labelSize, inkColor, 0.78f);
    }

    const Rectangle cartRectangle = inset(cellRect(view, sim.cart()), tile * 0.16f);
    DrawRectangleRounded(cartRectangle, 0.25f, 6, cartColor);
    drawFitted("CART", cartRectangle, std::max(12, tile / 6), WHITE, 0.2f);
    drawFitted(sim.cartFrozen() ? "FROZEN" : "MOVING", cartRectangle, std::max(10, tile / 8),
               sim.cartFrozen() ? Color{150, 210, 255, 255} : Color{255, 230, 140, 255}, 0.58f);

    const float radius = tile * 0.27f;
    for (Role role : allRoles) {
        const Vector2 center = cellCenter(view, sim.position(role));
        if (role == Role::Runner && sim.hasCore()) DrawCircleV(center, radius + 6, GOLD);
        DrawCircleV(center, radius, roleColor(role));
        DrawCircleLines(static_cast<int>(center.x), static_cast<int>(center.y), radius, WHITE);
        const std::string letter(1, roleName(role)[0]);
        const int size = std::max(16, tile / 3);
        DrawText(letter.c_str(), static_cast<int>(center.x) - MeasureText(letter.c_str(), size) / 2,
                 static_cast<int>(center.y) - size / 2, size, WHITE);
        if (role == Role::Runner && sim.hasCore()) {
            const Vector2 badge = {center.x + radius * 0.85f, center.y - radius * 0.85f};
            DrawPoly(badge, 4, radius * 0.4f, 0.0f, GOLD);
            DrawPolyLines(badge, 4, radius * 0.4f, 0.0f, Color{120, 80, 0, 255});
        }
        if (selected && *selected == role) {
            DrawRing(center, radius + 3, radius + 8, 0.0f, 360.0f, 48, inkColor);
        }
    }
}

void drawLegend(int x, int y) {
    DrawText("E Engineer   S Scout   R Runner   gold ring = carrying the core", x, y, 16, inkColor);
    DrawText("Engineer on the plate opens the gate. Scout on the switch freezes the cart.", x, y + 20, 16, inkColor);
    DrawText("Click a robot, then tiles to plan. Right click forces a target tile.", x, y + 40, 16, inkColor);
}

bool drawButton(Rectangle bounds, const char* label, bool enabled, bool highlighted) {
    const bool hover = enabled && CheckCollisionPointRec(GetMousePosition(), bounds);
    Color fill = Color{225, 232, 242, 255};
    if (!enabled) fill = Color{214, 214, 214, 255};
    else if (highlighted) fill = Color{255, 226, 140, 255};
    else if (hover) fill = Color{196, 218, 246, 255};
    DrawRectangleRec(bounds, fill);
    DrawRectangleLinesEx(bounds, 2, enabled ? Color{70, 90, 130, 255} : Color{170, 170, 170, 255});
    drawFitted(label, bounds, 18, enabled ? inkColor : Color{140, 140, 140, 255}, 0.5f - 9.0f / bounds.height);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

unsigned seedFromText(const std::string& text) {
    if (text.empty()) return 0;
    return static_cast<unsigned>(std::stoull(text));
}

LevelAction drawLevelControls(LevelControls& controls, int x, int y) {
    LevelAction action = LevelAction::None;
    if (drawButton(Rectangle{static_cast<float>(x), static_cast<float>(y), 110, 34}, "Fixed Map")) {
        action = LevelAction::LoadFixed;
    }
    if (drawButton(Rectangle{static_cast<float>(x + 118), static_cast<float>(y), 110, 34}, "Generate")) {
        action = LevelAction::Generate;
    }

    DrawText("Seed", x + 238, y + 8, 18, inkColor);
    const Rectangle box = {static_cast<float>(x + 284), static_cast<float>(y), 116, 34};
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        controls.seedFocused = CheckCollisionPointRec(GetMousePosition(), box);
    }
    if (controls.seedFocused) {
        int key = GetCharPressed();
        while (key > 0) {
            if (key >= '0' && key <= '9' && controls.seedText.size() < 10) {
                controls.seedText.push_back(static_cast<char>(key));
            }
            key = GetCharPressed();
        }
        if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !controls.seedText.empty()) {
            controls.seedText.pop_back();
        }
        if (IsKeyPressed(KEY_ENTER)) action = LevelAction::Generate;
    }
    DrawRectangleRec(box, WHITE);
    DrawRectangleLinesEx(box, controls.seedFocused ? 3 : 1, controls.seedFocused ? Color{40, 100, 220, 255} : GRAY);
    const std::string shown = controls.seedText + (controls.seedFocused ? "_" : "");
    DrawText(shown.c_str(), x + 292, y + 8, 18, inkColor);

    const std::string forceLabel = controls.forceReject ? "Force reject: ON" : "Force reject: OFF";
    if (drawButton(Rectangle{static_cast<float>(x + 408), static_cast<float>(y), 152, 34}, forceLabel.c_str(), true,
                   controls.forceReject)) {
        controls.forceReject = !controls.forceReject;
    }
    return action;
}

}
