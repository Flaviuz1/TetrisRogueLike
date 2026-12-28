#pragma once
// The main screen: drag pieces from your hand onto the board.
#include "game.cpp"
#include "scoring.cpp"
#include "lab_scene.cpp"
#include "scene.cpp"
#include "combat.cpp"

class FightResultScene : public Scene {
    Game& game;
    bool victory;
    bool boss;
public:
    FightResultScene(Game& game, bool victory, bool boss) : game(game), victory(victory), boss(boss) {}
    void update(Scenes& scenes) override {
        if (IsKeyPressed(KEY_ENTER) || clicked(RESULT_BUTTON)) {
            if (!victory || boss) game.newRun(CLASSIC_DECK);
            scenes.pop();
        }
    }
    void draw() const override {
        const char* message = boss && victory ? "Run won" : victory ? "Fight won!" : "Fight lost";
        DrawText(message, RESULT_TEXT_X, RESULT_TEXT_Y, 60, WHITE);
        drawButton(RESULT_BUTTON, "Continue", DARKGREEN);
    }
};

class BoardScene : public Scene {
    Game& game;
    Combat combat;
    bool bossFight;
    bool finished = false;
    int dragged = 0;                   // piece id, 0 = nothin
    int pendingAttack = 0;

    void finishTurn(Scenes& scenes) {
        game.endTurn();
        layoutHand();
        if (combat.won()) {
            finished = true;
            scenes.push(std::make_unique<FightResultScene>(game, true, bossFight));
        }
    }
    void endTurn(Scenes& scenes) {
        ScoreResult score = calculateScore(game.board);
        int incoming = combat.incoming();
        game.hp -= std::max(0, incoming - score.score);
        pendingAttack = std::max(0, score.score - incoming);
        if (game.hp <= 0) {
            finished = true;
            scenes.push(std::make_unique<FightResultScene>(game, false, bossFight));
        } else if (pendingAttack > 0) {
            int onlyLivingEnemy = -1;
            int livingEnemies = 0;
            for (int i = 0; i < static_cast<int>(combat.enemies.size()); ++i) {
                if (combat.enemies[i].hp > 0) { onlyLivingEnemy = i; ++livingEnemies; }
            }
            if (livingEnemies == 1) {
                combat.damageEnemy(onlyLivingEnemy, pendingAttack);
                pendingAttack = 0;
                finishTurn(scenes);
            }
        } else {
            finishTurn(scenes);
        }
    }
    void applyAttack(Scenes& scenes, int target, bool split) {
        if (split) combat.splitDamage(pendingAttack);
        else combat.damageEnemy(target, pendingAttack);
        pendingAttack = 0;
        finishTurn(scenes);
    }

    void layoutHand() {
        float width = 0;
        for (const auto& p : game.hand) width += (p.width() + 1) * HAND_SQUARE;
        float x = BOARD_CENTER_X - width / 2;
        for (auto& p : game.hand) {
            p.home = { x, HAND_BASELINE_Y - p.height() * HAND_SQUARE };
            if (!game.board.has(p.id)) p.moveTo(p.home, HAND_SQUARE);
            x += (p.width() + 1) * HAND_SQUARE;
        }
    }
    void start(bool boss = false) {
        game.startFight();
        bossFight = boss;
        if (bossFight) combat.startBossFight();
        else combat.startFight1();
        dragged = 0;
        layoutHand();
    }

public:
    BoardScene(Game& game, bool boss = false) : game(game), bossFight(boss) { start(boss); }

    void resume() override { if (!finished) layoutHand(); }

    void update(Scenes& scenes) override {
        if (finished) { scenes.pop(); return; }
        Vector2 mouse = GetMousePosition();

        if (pendingAttack > 0) {
            if (clicked(SPLIT_BUTTON)) { applyAttack(scenes, 0, true); return; }
            for (int i = 0; i < static_cast<int>(combat.enemies.size()); ++i) {
                Rectangle box{ ENEMY_START_X + i * (ENEMY_BOX_W + ENEMY_GAP), ENEMY_START_Y, ENEMY_BOX_W, ENEMY_BOX_H };
                if (combat.enemies[i].hp > 0 && clicked(box)) { applyAttack(scenes, i, false); return; }
            }
            return;
        }

        for (auto& p : game.hand)
            if (p.id != dragged) p.animate();

        if (!dragged) {
            if (IsKeyPressed(KEY_ENTER) || clicked(END_TURN_BUTTON)) { endTurn(scenes); return; }
            // testing shortcuts
            if (IsKeyPressed(KEY_ONE)) { game.replaceDeckForTesting(CLASSIC_DECK); layoutHand(); }
            if (IsKeyPressed(KEY_TWO)) { game.replaceDeckForTesting(FUNKY_DECK); layoutHand(); }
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

        Vector2 o = game.board.origin();
        GridPos at = p->dropCell(mouse, o, BOARD_SQUARE);
        if (game.board.canPlace(*p, at)) {
            game.board.place(*p, at);
            p->moveTo({o.x + at.x * BOARD_SQUARE, o.y + at.y * BOARD_SQUARE}, BOARD_SQUARE);
        } else {
            p->moveTo(p->home, HAND_SQUARE);
        }
        layoutHand();
    }

    void draw() const override {
        DrawRectangle(0, 0, SIDE_PANEL_W, SCREEN_H, Fade(DARKGRAY, 0.6f));
        DrawText(TextFormat("HP: %d", game.hp), 55, 80, 42, WHITE);
        DrawText(TextFormat("Draw: %d", (int)game.drawPile.size()), 55, 160, 26, WHITE);
        DrawText(TextFormat("Discard: %d", (int)game.discard.size()), 55, 200, 26, WHITE);
        ScoreResult score = calculateScore(game.board);
        DrawText(TextFormat("%d x %d = %d", score.chips, score.multiplier, score.score), 55, 270, 28, WHITE);
        DrawText("R rotate  F flip  Enter end turn  L lab", 55, 370, 20, GRAY);
        DrawText("B board size", 55, 400, 20, GRAY);
        drawButton(END_TURN_BUTTON, "End turn", DARKGREEN);
        DrawText(bossFight ? "Boss" : "Fight", 480, 25, 28, GRAY);
        for (size_t i = 0; i < combat.enemies.size(); ++i) {
            Rectangle box{ ENEMY_START_X + static_cast<float>(i) * (ENEMY_BOX_W + ENEMY_GAP), ENEMY_START_Y, ENEMY_BOX_W, ENEMY_BOX_H };
            DrawRectangleRec(box, combat.enemies[i].hp > 0 ? DARKBLUE : DARKGRAY);
            DrawRectangleLinesEx(box, 3, combat.enemies[i].hp > 0 ? WHITE : GRAY);
            DrawText(TextFormat("Enemy %d", static_cast<int>(i + 1)), static_cast<int>(box.x + 25), static_cast<int>(box.y + 25), 30, WHITE);
            DrawText(TextFormat("HP: %d", combat.enemies[i].hp), static_cast<int>(box.x + 25), static_cast<int>(box.y + 85), 28, WHITE);
            DrawText(TextFormat("Damage: %d", combat.enemies[i].damage), static_cast<int>(box.x + 25), static_cast<int>(box.y + 135), 25, WHITE);
        }
        DrawText(TextFormat("Incoming: %d", combat.incoming()), 1480, 25, 24, ORANGE);
        if (pendingAttack > 0) {
            int livingEnemies = 0;
            for (const auto& enemy : combat.enemies) if (enemy.hp > 0) ++livingEnemies;
            if (livingEnemies > 1) {
                DrawText(TextFormat("Deal %d damage: click an enemy or split equally", pendingAttack), 520, 285, 28, YELLOW);
                drawButton(SPLIT_BUTTON, "Split equally", PURPLE);
            }
        }
        game.board.draw();
        for (const auto& p : game.hand)
            if (p.id != dragged) p.draw();
        for (const auto& p : game.hand)                // held piece on top
            if (p.id == dragged) p.draw();
    }
};
