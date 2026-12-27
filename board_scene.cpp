#pragma once
// The main screen: drag pieces from your hand onto the board.
#include "game.cpp"
#include "scoring.cpp"
#include "lab_scene.cpp"
#include "scene.cpp"

class BoardScene : public Scene {
    static constexpr float HAND_SQUARE = 40;
    static constexpr Rectangle LAB_ZONE{ 1560, 380, 220, 220 };

    Game& game;
    int dragged = 0;                   // piece id, 0 = nothin

    void layoutHand() {
        float x = 100, y = 780;
        for (auto& p : game.hand) {
            if (x + p.width() * HAND_SQUARE > 1820) { x = 100; y += 170; }
            p.home = { x, y };
            if (!game.board.has(p.id)) p.moveTo(p.home, HAND_SQUARE);
            x += (p.width() + 1) * HAND_SQUARE;
        }
    }
    void start(const std::vector<Shape>& deck) {
        game.newRun(deck);
        dragged = 0;
        layoutHand();
    }

public:
    BoardScene(Game& game) : game(game) { start(CLASSIC_DECK); }

    void resume() override { layoutHand(); }

    void update(Scenes& scenes) override {
        Vector2 mouse = GetMousePosition();

        for (auto& p : game.hand)
            if (p.id != dragged) p.animate();

        if (!dragged) {
            if (IsKeyPressed(KEY_ENTER)) { game.endTurn(); layoutHand(); }
            // testing shortcuts
            if (IsKeyPressed(KEY_ONE)) start(CLASSIC_DECK);
            if (IsKeyPressed(KEY_TWO)) start(FUNKY_DECK);
            if (IsKeyPressed(KEY_B)) {                 // next board size
                game.board.size = game.board.size == MAX_BOARD ? 4 : game.board.size + 1;
                game.board.clear();
                layoutHand();
            }
            if (IsKeyPressed(KEY_L)) {                 // "found a lab on the path"
                scenes.push(std::make_unique<LabScene>(game));
                return;
            }
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
                for (auto it = game.hand.rbegin(); it != game.hand.rend(); ++it)
                    if (it->contains(mouse)) {
                        dragged = it->id;
                        game.board.remove(dragged);
                        break;
                    }
        }

        Piece* p = game.find(dragged);
        if (!p) return;

        if (IsKeyPressed(KEY_R)) p->rotate();
        if (IsKeyPressed(KEY_F)) p->flip();
        p->follow(mouse, BOARD_SQUARE);

        if (!IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) return;
        dragged = 0;

        if (CheckCollisionPointRec(mouse, LAB_ZONE)) {
            p->moveTo(p->home, HAND_SQUARE);           // where it goes if cancelled
            scenes.push(std::make_unique<LabScene>(game, p->id));
            return;
        }

        Vector2 o = game.board.origin();
        GridPos at = p->dropCell(mouse, o, BOARD_SQUARE);
        if (game.board.canPlace(*p, at)) {
            game.board.place(*p, at);
            p->moveTo({o.x + at.x * BOARD_SQUARE, o.y + at.y * BOARD_SQUARE}, BOARD_SQUARE);
        } else {
            p->moveTo(p->home, HAND_SQUARE);
        }
    }

    void draw() const override {
        DrawText("R rotate  F flip  Enter end turn  |  1 classic deck  2 funky deck  B board size  L random lab",
                 40, 30, 24, GRAY);
        DrawText(TextFormat("Draw: %d  Hand: %d  Discard: %d", (int)game.drawPile.size(), (int)game.hand.size(), (int)game.discard.size()), 40, 65, 24, WHITE);
        ScoreResult score = calculateScore(game.board);
        DrawText(TextFormat("%d x %d", score.chips, score.multiplier), 40, 100, 30, WHITE);
        DrawRectangleLinesEx(LAB_ZONE, 4, PURPLE);
        DrawText("LAB", 1630, 470, 40, PURPLE);
        game.board.draw();
        for (const auto& p : game.hand)
            if (p.id != dragged) p.draw();
        for (const auto& p : game.hand)                // held piece on top
            if (p.id == dragged) p.draw();
    }
};
