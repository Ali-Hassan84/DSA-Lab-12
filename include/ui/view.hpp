#pragma once

#include "raylib.h"
#include "simulation.hpp"

#include <optional>
#include <string>

namespace relay::ui {

inline constexpr int windowWidth = 1200;
inline constexpr int windowHeight = 760;
inline constexpr int boardX = 24;
inline constexpr int boardY = 96;
inline constexpr int boardMax = 560;
inline constexpr int panelX = 620;
inline constexpr int panelWidth = 560;

struct BoardView {
    int originX;
    int originY;
    int tileSize;
};

BoardView makeBoardView(const Level& level);
Rectangle cellRect(const BoardView& view, Cell cell);
Vector2 cellCenter(const BoardView& view, Cell cell);
std::optional<Cell> cellFromMouse(const BoardView& view, const Level& level, Vector2 mouse);
Color roleColor(Role role);

void drawBoard(const Simulation& sim, const BoardView& view, std::optional<Role> selected);
void drawLegend(int x, int y);
void drawFitted(const std::string& text, Rectangle rect, int preferred, Color color, float yFraction);
bool drawButton(Rectangle bounds, const char* label, bool enabled = true, bool highlighted = false);

struct LevelControls {
    std::string seedText = "2026";
    bool seedFocused = false;
    bool forceReject = false;
};

enum class LevelAction { None, LoadFixed, Generate };

LevelAction drawLevelControls(LevelControls& controls, int x, int y);
unsigned seedFromText(const std::string& text);

}
