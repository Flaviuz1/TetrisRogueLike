#pragma once
#include "game.cpp"
#include "scene.cpp"

constexpr int REMOVE_PICK_COLUMNS = 4;
constexpr int REMOVE_PICK_X = 380;
constexpr int REMOVE_PICK_Y = 180;
constexpr int REMOVE_PICK_W = 350;
constexpr int REMOVE_PICK_H = 110;
constexpr int REMOVE_PICK_GAP_X = 22;
constexpr int REMOVE_PICK_GAP_Y = 20;

class PieceRemovalScene : public Scene {
    Game& game;
    int cost;
    bool raisesPrice;
    float scroll = 0;
public:
    PieceRemovalScene(Game& game, int cost, bool raisesPrice = false) : game(game), cost(cost), raisesPrice(raisesPrice) {}
    void update(Scenes& scenes) override {
        scroll = std::clamp(scroll - GetMouseWheelMove() * 80, 0.0f, 1600.0f);
        if (IsKeyPressed(KEY_ESCAPE)) { scenes.pop(); return; }
        std::vector<int> ids;
        for (const Piece& piece : game.drawPile) ids.push_back(piece.id);
        for (const Piece& piece : game.hand) ids.push_back(piece.id);
        for (const Piece& piece : game.discard) ids.push_back(piece.id);
        if (ids.size() <= 1 || game.money < cost) return;
        for (size_t index = 0; index < ids.size(); ++index) {
            int column = static_cast<int>(index % REMOVE_PICK_COLUMNS);
            int row = static_cast<int>(index / REMOVE_PICK_COLUMNS);
            Rectangle card{static_cast<float>(REMOVE_PICK_X + column * (REMOVE_PICK_W + REMOVE_PICK_GAP_X)),
                           static_cast<float>(REMOVE_PICK_Y + row * (REMOVE_PICK_H + REMOVE_PICK_GAP_Y) - scroll),
                           static_cast<float>(REMOVE_PICK_W), static_cast<float>(REMOVE_PICK_H)};
            if (!clicked(card)) continue;
            if (game.removePiece(ids[index])) {
                game.money -= cost;
                if (raisesPrice) ++game.piecesRemoved;
            }
            scenes.pop();
            return;
        }
    }
    void draw() const override {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, Fade(BLACK, 0.92f));
        DrawText(cost ? "Choose a piece to remove" : "Choose a piece to remove", 380, 50, 36, WHITE);
        DrawText(TextFormat("Cost: $%d", cost), 380, 100, 26, YELLOW);
        std::vector<const Piece*> pieces;
        for (const Piece& piece : game.drawPile) pieces.push_back(&piece);
        for (const Piece& piece : game.hand) pieces.push_back(&piece);
        for (const Piece& piece : game.discard) pieces.push_back(&piece);
        for (size_t index = 0; index < pieces.size(); ++index) {
            int column = static_cast<int>(index % REMOVE_PICK_COLUMNS);
            int row = static_cast<int>(index / REMOVE_PICK_COLUMNS);
            Rectangle card{static_cast<float>(REMOVE_PICK_X + column * (REMOVE_PICK_W + REMOVE_PICK_GAP_X)),
                           static_cast<float>(REMOVE_PICK_Y + row * (REMOVE_PICK_H + REMOVE_PICK_GAP_Y) - scroll),
                           static_cast<float>(REMOVE_PICK_W), static_cast<float>(REMOVE_PICK_H)};
            if (card.y + card.height < 130 || card.y > SCREEN_H) continue;
            DrawRectangleRec(card, DARKGRAY);
            DrawRectangleLinesEx(card, 2, WHITE);
            DrawText(TextFormat("Piece %d  |  %d cells", pieces[index]->id, static_cast<int>(pieces[index]->cells.size())),
                     static_cast<int>(card.x + 15), static_cast<int>(card.y + 38), 20, WHITE);
        }
    }
};
