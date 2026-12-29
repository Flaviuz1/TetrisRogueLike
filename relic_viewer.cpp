#pragma once
#include "game.cpp"
#include "scene.cpp"

constexpr int RELIC_VIEW_X = 100;
constexpr int RELIC_VIEW_Y = 145;
constexpr int RELIC_VIEW_COLUMNS = 3;
constexpr int RELIC_VIEW_CARD_W = 550;
constexpr int RELIC_VIEW_CARD_H = 105;
constexpr int RELIC_VIEW_GAP_X = 30;
constexpr int RELIC_VIEW_GAP_Y = 18;

class RelicViewerScene : public Scene {
    Game& game;
    float scroll = 0;
public:
    explicit RelicViewerScene(Game& game) : game(game) {}
    void update(Scenes& scenes) override {
        scroll = std::clamp(scroll - GetMouseWheelMove() * 80, 0.0f, 1600.0f);
        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_G) || clicked({1580, 40, 260, 60})) scenes.pop();
    }
    void draw() const override {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, Fade(BLACK, 0.94f));
        DrawText("Relics", 80, 45, 40, WHITE);
        drawButton({1580, 40, 260, 60}, "Close", DARKGRAY);
        for (size_t index = 0; index < game.relics.size(); ++index) {
            const RelicDefinition& relic = game.relicData.get(game.relics[index]);
            int column = static_cast<int>(index % RELIC_VIEW_COLUMNS);
            int row = static_cast<int>(index / RELIC_VIEW_COLUMNS);
            Rectangle card{static_cast<float>(RELIC_VIEW_X + column * (RELIC_VIEW_CARD_W + RELIC_VIEW_GAP_X)),
                           static_cast<float>(RELIC_VIEW_Y + row * (RELIC_VIEW_CARD_H + RELIC_VIEW_GAP_Y) - scroll),
                           static_cast<float>(RELIC_VIEW_CARD_W), static_cast<float>(RELIC_VIEW_CARD_H)};
            if (card.y + card.height < 130 || card.y > SCREEN_H) continue;
            DrawRectangleRec(card, DARKGRAY);
            DrawRectangleLinesEx(card, 2, WHITE);
            DrawCircleV({card.x + 42, card.y + 48}, 25, GOLD);
            DrawText(TextFormat("%c", relic.icon), static_cast<int>(card.x + 32), static_cast<int>(card.y + 34), 25, BLACK);
            DrawText(relic.name.c_str(), static_cast<int>(card.x + 82), static_cast<int>(card.y + 12), 21, WHITE);
            DrawText(relic.tooltip.c_str(), static_cast<int>(card.x + 82), static_cast<int>(card.y + 47), 16, LIGHTGRAY);
        }
        if (game.relics.empty()) DrawText("No relics yet", 100, 160, 25, GRAY);
        DrawText("Scroll to view all relics", 80, SCREEN_H - 35, 18, GRAY);
    }
};
