#include "raylib.h"
#include "ui/app.hpp"

int main() {
    InitWindow(relay::ui::windowWidth, relay::ui::windowHeight, "Core Relay");
    SetTargetFPS(60);

    relay::ui::App app;
    while (!WindowShouldClose()) {
        app.frame();
    }

    CloseWindow();
    return 0;
}
