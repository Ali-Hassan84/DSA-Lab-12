#include "raylib.h"

#include <string>

namespace {

constexpr int gridSize = 5;
constexpr int tileSize = 80;
constexpr int originX = 40;
constexpr int originY = 120;
constexpr float tickSeconds = 0.5f;

bool button(Rectangle bounds, const char* label, bool highlighted) {
    const bool hover = CheckCollisionPointRec(GetMousePosition(), bounds);
    DrawRectangleRec(bounds, highlighted ? Color{255, 226, 140, 255} : hover ? Color{196, 218, 246, 255} : Color{225, 232, 242, 255});
    DrawRectangleLinesEx(bounds, 2, Color{70, 90, 130, 255});
    DrawText(label, static_cast<int>(bounds.x) + 14, static_cast<int>(bounds.y) + 10, 20, DARKGRAY);
    return hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

}

int main() {
    InitWindow(640, 640, "Core Relay Warm-up");
    SetTargetFPS(60);

    int tick = 0;
    bool running = false;
    float timer = 0.0f;
    int selectedRow = -1;
    int selectedCol = -1;

    while (!WindowShouldClose()) {
        if (running) {
            timer += GetFrameTime();
            while (timer >= tickSeconds) {
                ++tick;
                timer -= tickSeconds;
            }
        }

        const Vector2 mouse = GetMousePosition();
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            const bool inside = mouse.x >= originX && mouse.y >= originY && mouse.x < originX + gridSize * tileSize &&
                                mouse.y < originY + gridSize * tileSize;
            if (inside) {
                selectedCol = static_cast<int>((mouse.x - originX) / tileSize);
                selectedRow = static_cast<int>((mouse.y - originY) / tileSize);
            }
        }

        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawText(("Tick " + std::to_string(tick)).c_str(), 40, 24, 32, DARKGRAY);

        if (button(Rectangle{200, 20, 100, 40}, "Step", false) && !running) ++tick;
        if (button(Rectangle{310, 20, 100, 40}, "Run", running)) running = true;
        if (button(Rectangle{420, 20, 100, 40}, "Pause", !running)) running = false;

        const std::string selectedText = selectedRow < 0
            ? std::string("Selected: none")
            : std::string("Selected: ") + static_cast<char>('A' + selectedCol) + std::to_string(selectedRow + 1) +
                  " (row " + std::to_string(selectedRow) + ", col " + std::to_string(selectedCol) + ")";
        DrawText(selectedText.c_str(), 40, 80, 20, DARKGRAY);

        for (int r = 0; r < gridSize; ++r) {
            for (int c = 0; c < gridSize; ++c) {
                const Rectangle rect = {static_cast<float>(originX + c * tileSize), static_cast<float>(originY + r * tileSize),
                                        static_cast<float>(tileSize), static_cast<float>(tileSize)};
                const bool selected = r == selectedRow && c == selectedCol;
                DrawRectangleRec(rect, selected ? Color{255, 226, 140, 255} : Color{234, 230, 216, 255});
                DrawRectangleLinesEx(rect, selected ? 4 : 1, selected ? Color{200, 120, 0, 255} : GRAY);
                const std::string name = std::string(1, static_cast<char>('A' + c)) + std::to_string(r + 1);
                DrawText(name.c_str(), static_cast<int>(rect.x) + 6, static_cast<int>(rect.y) + 6, 16, DARKGRAY);
            }
        }

        DrawText(running ? "Running" : "Paused", 40, 540, 20, running ? DARKGREEN : MAROON);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
