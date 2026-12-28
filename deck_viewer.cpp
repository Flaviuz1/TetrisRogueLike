#pragma once
#include "game.cpp"
#include "scene.cpp"

constexpr int DECK_COLUMNS = 5;
constexpr int DECK_CARD_X = 70;
constexpr int DECK_CARD_Y = 150;
constexpr int DECK_CARD_W = 340;
constexpr int DECK_CARD_H = 190;
constexpr int DECK_CARD_GAP_X = 25;
constexpr int DECK_CARD_GAP_Y = 24;
constexpr float DECK_CELL_SIZE = 25;
constexpr int DECK_SCROLL_STEP = 80;

inline const char* pieceEffectName(PieceMod effect) {
    switch (effect) {
    case PieceMod::None: return "None";
    case PieceMod::MagicFamily: return "Magic Family";
    case PieceMod::United: return "United";
    case PieceMod::LazyGenius: return "Lazy Genius";
    case PieceMod::Wordle: return "Wordle";
    case PieceMod::NoTax: return "No Tax";
    case PieceMod::Vodka: return "Vodka";
    case PieceMod::Bribe: return "Bribe";
    }
    return "?";
}
inline const char* cellEffectName(SquareMod effect) {
    switch (effect) {
    case SquareMod::None: return "";
    case SquareMod::Strong: return "Strong";
    case SquareMod::TeamPlayer: return "Team Player";
    case SquareMod::Couple: return "Couple";
    case SquareMod::Charisma: return "Charisma";
    case SquareMod::BleedingEdge: return "Bleeding Edge";
    case SquareMod::SleepingPills: return "Sleeping Pills";
    case SquareMod::PackOf6: return "Pack of 6";
    case SquareMod::Phantom: return "Phantom";
    case SquareMod::Levitate: return "Levitate";
    }
    return "?";
}

class DeckViewerScene : public Scene {
    Game& game;
    float scroll = 0;
    std::vector<std::pair<const Piece*, const char*>> pieces() const {
        std::vector<std::pair<const Piece*, const char*>> result;
        for (const Piece& piece : game.drawPile) result.push_back({&piece, "Draw pile"});
        for (const Piece& piece : game.hand) result.push_back({&piece, "Hand"});
        for (const Piece& piece : game.discard) result.push_back({&piece, "Discard"});
        return result;
    }
public:
    explicit DeckViewerScene(Game& game) : game(game) {}
    void update(Scenes& scenes) override {
        scroll = std::clamp(scroll - GetMouseWheelMove() * DECK_SCROLL_STEP, 0.0f, 5000.0f);
        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_D) || clicked({1580, 40, 260, 60})) scenes.pop();
    }
    void draw() const override {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, Fade(BLACK, 0.94f));
        DrawText("Deck", 80, 45, 40, WHITE);
        drawButton({1580, 40, 260, 60}, "Close", DARKGRAY);
        std::vector<std::pair<const Piece*, const char*>> all = pieces();
        DrawText(TextFormat("%d pieces", static_cast<int>(all.size())), 300, 55, 24, GRAY);
        for (size_t index = 0; index < all.size(); ++index) {
            int column = static_cast<int>(index % DECK_COLUMNS);
            int row = static_cast<int>(index / DECK_COLUMNS);
            Rectangle card{static_cast<float>(DECK_CARD_X + column * (DECK_CARD_W + DECK_CARD_GAP_X)),
                           static_cast<float>(DECK_CARD_Y + row * (DECK_CARD_H + DECK_CARD_GAP_Y) - scroll),
                           static_cast<float>(DECK_CARD_W), static_cast<float>(DECK_CARD_H)};
            if (card.y + card.height < 130 || card.y > SCREEN_H) continue;
            DrawRectangleRec(card, DARKGRAY);
            DrawRectangleLinesEx(card, 2, GRAY);
            const Piece& piece = *all[index].first;
            DrawText(TextFormat("Piece %d  |  %s", piece.id, all[index].second), static_cast<int>(card.x + 12), static_cast<int>(card.y + 10), 18, WHITE);
            int originX = static_cast<int>(card.x + 14);
            int originY = static_cast<int>(card.y + 42);
            std::string cellEffects;
            for (const Cell& cell : piece.cells) {
                Rectangle cellRect{originX + cell.x * DECK_CELL_SIZE, originY + cell.y * DECK_CELL_SIZE, DECK_CELL_SIZE, DECK_CELL_SIZE};
                DrawRectangleRec(cellRect, SKYBLUE);
                DrawRectangleLinesEx(cellRect, 1, BLACK);
                if (cell.mod != SquareMod::None) {
                    if (!cellEffects.empty()) cellEffects += ", ";
                    cellEffects += cellEffectName(cell.mod);
                }
            }
            DrawText(TextFormat("Cells: %s", cellEffects.empty() ? "None" : cellEffects.c_str()), static_cast<int>(card.x + 150), static_cast<int>(card.y + 55), 16, YELLOW);
            DrawText(TextFormat("Piece: %s", pieceEffectName(piece.mod)), static_cast<int>(card.x + 12), static_cast<int>(card.y + 150), 17, ORANGE);
        }
        DrawText("Scroll to view all pieces", 80, SCREEN_H - 35, 18, GRAY);
    }
};
