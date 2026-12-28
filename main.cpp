// Build ONLY this file: the other .cpp files are included from here.
#include "map_scene.cpp"
#include <exception>
#include <iostream>

int main() {
    try {
    Game game; // validates required game data before opening a window
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(1280, 720, "Tetris Roguelike");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);              // Esc is used by scenes

    RenderTexture2D canvas = LoadRenderTexture(SCREEN_W, SCREEN_H);

    Scenes scenes;
    scenes.push(std::make_unique<MenuScene>(game));
    scenes.apply();

    while (!WindowShouldClose() && !exitRequested()) {
        if (IsKeyPressed(KEY_F11)) ToggleBorderlessWindowed();

        // biggest 16:9 area that fits in the window, centred
        float scale = std::min((float)GetScreenWidth() / SCREEN_W, (float)GetScreenHeight() / SCREEN_H);
        SetTextureFilter(canvas.texture, std::round(scale) == scale ? TEXTURE_FILTER_POINT : TEXTURE_FILTER_BILINEAR);
        Rectangle view{ (GetScreenWidth() - SCREEN_W * scale) / 2,
                        (GetScreenHeight() - SCREEN_H * scale) / 2,
                        SCREEN_W * scale, SCREEN_H * scale };

        // make GetMousePosition() answer in canvas coordinates
        if (scale > 0) {               // 0 while minimised
            SetMouseOffset((int)-view.x, (int)-view.y);
            SetMouseScale(1 / scale, 1 / scale);
        }
        scenes.update();

        BeginTextureMode(canvas);
        ClearBackground(BLACK);
        scenes.draw();
        EndTextureMode();

        BeginDrawing();
        ClearBackground(DARKGRAY);     // bars, if the window is not 16:9
        // negative height because render textures are stored upside down
        DrawTexturePro(canvas.texture, {0, 0, (float)SCREEN_W, -(float)SCREEN_H}, view, {0, 0}, 0, WHITE);
        EndDrawing();
    }

    UnloadRenderTexture(canvas);
    CloseWindow();
    return 0;
    } catch (const std::exception& error) {
        std::cerr << "Game startup failed: " << error.what() << '\n';
        return 1;
    }
}
