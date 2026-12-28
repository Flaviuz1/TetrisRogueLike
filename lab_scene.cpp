#pragma once
// The lab: glue addons onto one piece. It works on copies,
// so nothing changes in the run until you press Done.
#include "game.cpp"
#include "scene.cpp"

class LabScene : public Scene {
    static constexpr float SQUARE = 90;       // size on the work area
    static constexpr float SMALL = 45;        // size in the tray
    static constexpr Rectangle BUTTON{ 860, 920, 200, 60 };

    struct Addon {
        Piece shape;
        bool placed = false;
        int gx = 0, gy = 0;            // position relative to the piece's (0,0)
    };

    Game& game;
    Piece base;                        // copy of the piece being worked on
    bool chosen = false;
    std::vector<Piece> choices;        // copies of the deck, if none was chosen
    std::vector<Addon> addons;
    int held = -1;                     // index in addons, -1 = nothing
    Vector2 origin{};                  // screen position of the piece's (0,0)

    void choose(const Piece& piece) {
        base = piece;
        chosen = true;
        origin = { SCREEN_W / 2.0f - base.width() * SQUARE / 2,
                   SCREEN_H / 2.0f - base.height() * SQUARE / 2 };
        base.moveTo(origin, SQUARE);
    }

    // no overlap, and the result still fits on the biggest board
    bool fits(const Piece& shape, int gx, int gy) const {
        std::vector<Cell> taken = base.cells;
        for (const auto& a : addons)
            if (a.placed)
                for (const auto& c : a.shape.cells) taken.push_back({c.x + a.gx, c.y + a.gy});

        for (const auto& c : shape.cells) {
            int x = c.x + gx, y = c.y + gy;
            for (const auto& t : taken) {
                if (t.x == x && t.y == y) return false;
                if (std::abs(t.x - x) >= MAX_BOARD || std::abs(t.y - y) >= MAX_BOARD) return false;
            }
        }
        return true;
    }

    // the piece plus every addon connected to it, directly or through others
    std::vector<Cell> build(std::vector<bool>& used) const {
        std::vector<Cell> cells = base.cells;
        used.assign(addons.size(), false);
        bool grew = true;
        while (grew) {
            grew = false;
            for (size_t i = 0; i < addons.size(); i++) {
                const Addon& a = addons[i];
                if (!a.placed || used[i]) continue;

                bool touching = false;
                for (const auto& c : a.shape.cells)
                    for (const auto& d : cells)
                        if (std::abs(c.x + a.gx - d.x) + std::abs(c.y + a.gy - d.y) == 1)
                            touching = true;
                if (!touching) continue;

                for (const auto& c : a.shape.cells)
                    cells.push_back({c.x + a.gx, c.y + a.gy, c.mod});
                used[i] = true;
                grew = true;
            }
        }
        return cells;
    }

    bool anyConnected() const {
        std::vector<bool> used;
        build(used);
        return std::find(used.begin(), used.end(), true) != used.end();
    }

    void apply() {
        std::vector<bool> used;
        std::vector<Cell> cells = build(used);
        Piece* piece = game.find(base.id);
        if (!piece || !anyConnected()) return;

        piece->cells = cells;
        piece->normalize();
        piece->pos = base.pos;         // so it flies back from the lab
        piece->size = base.size;
        game.board.remove(piece->id);  // new shape, so it leaves the board

        for (size_t i = 0; i < addons.size(); i++) {
            if (!used[i]) continue;
            int id = addons[i].shape.id;
            std::erase_if(game.addons, [id](const Piece& p) { return p.id == id; });
        }
    }

    void backToSelector() {
        chosen = false;
        held = -1;
        for (auto& a : addons) {
            a.placed = false;
            a.shape.pos = a.shape.target = a.shape.home;
            a.shape.size = a.shape.targetSize = SMALL;
        }
    }

public:
    // pieceId = 0 lets the player pick (for a lab found on the path)
    LabScene(Game& game, int pieceId = 0) : game(game) {
        for (size_t i = 0; i < game.addons.size(); i++) {
            Addon a{ game.addons[i] };
            a.shape.home = { i % 2 ? 1650.0f : 120.0f, 120.0f + (i / 2) * 170 };
            a.shape.pos = a.shape.target = a.shape.home;
            a.shape.size = a.shape.targetSize = SMALL;
            addons.push_back(a);
        }
        if (Piece* p = game.find(pieceId)) {
            choose(*p);
        } else {
            float x = 430, y = 320;
            std::vector<Piece> available;
            available.insert(available.end(), game.drawPile.begin(), game.drawPile.end());
            available.insert(available.end(), game.hand.begin(), game.hand.end());
            available.insert(available.end(), game.discard.begin(), game.discard.end());
            for (Piece p : available) {
                if (x + p.width() * 40 > 1800) { x = 430; y += 180; }
                p.pos = p.target = { x, y };
                p.size = p.targetSize = 40;
                x += (p.width() + 1) * 40;
                choices.push_back(p);
            }
        }
    }

    void update(Scenes& scenes) override {
        Vector2 mouse = GetMousePosition();
        bool cancel = IsKeyPressed(KEY_ESCAPE) ||
                      (held < 0 && clicked(BUTTON) && !anyConnected());
        if (chosen && cancel && !choices.empty()) { backToSelector(); return; }
        if (IsKeyPressed(KEY_ESCAPE)) { scenes.pop(); return; }

        if (!chosen) {
            if (clicked(BUTTON)) { scenes.pop(); return; }
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
                for (const auto& p : choices)
                    if (p.contains(mouse)) { choose(p); break; }
            return;
        }

        base.animate(0.2f);
        for (int i = 0; i < (int)addons.size(); i++)
            if (i != held) addons[i].shape.animate();

        if (held < 0) {
            if (clicked(BUTTON)) { apply(); scenes.pop(); return; }
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
                for (int i = (int)addons.size() - 1; i >= 0; i--)
                    if (addons[i].shape.contains(mouse)) {
                        held = i;
                        addons[i].placed = false;
                        break;
                    }
            if (held < 0) return;
        }

        Addon& a = addons[held];
        if (IsKeyPressed(KEY_R)) a.shape.rotate();
        if (IsKeyPressed(KEY_F)) a.shape.flip();
        a.shape.follow(mouse, SQUARE);

        if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) {
            GridPos at = a.shape.dropCell(mouse, origin, SQUARE);
            if (fits(a.shape, at.x, at.y)) {
                a.placed = true;
                a.gx = at.x;
                a.gy = at.y;
                a.shape.moveTo({origin.x + at.x * SQUARE, origin.y + at.y * SQUARE}, SQUARE);
            } else {
                a.shape.moveTo(a.shape.home, SMALL);
            }
            held = -1;
        }
    }

    void draw() const override {
        DrawText("LAB", 60, 40, 50, PURPLE);
        if (!chosen) {
            DrawText("Pick a piece to work on", 700, 180, 40, WHITE);
            for (const auto& p : choices) p.draw();
            drawButton(BUTTON, "Leave", DARKGRAY);
            return;
        }
        DrawText("Drag addons so they touch the piece.  R rotate, F flip, Esc cancel", 460, 50, 28, GRAY);
        std::vector<bool> used;
        build(used);
        base.draw();
        for (int i = 0; i < (int)addons.size(); i++)   // faded = placed but not connected
            if (i != held) addons[i].shape.draw(addons[i].placed && !used[i] ? 0.4f : 1.0f);
        if (held >= 0) addons[held].shape.draw();
        bool any = anyConnected();
        drawButton(BUTTON, any ? "Done" : "Nevermind", any ? DARKGREEN : DARKGRAY);
    }
};
