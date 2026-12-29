#pragma once
// The main screen: drag pieces from your hand onto the board.
#include "game.cpp"
#include "scoring.cpp"
#include "lab_scene.cpp"
#include "scene.cpp"
#include "combat.cpp"
#include "deck_viewer.cpp"
#include "relic_viewer.cpp"
#include <unordered_set>

std::unique_ptr<Scene> createPauseScene(Game& game);
std::unique_ptr<Scene> createRunSummaryScene(Game& game, bool won);
void unlockAscension(int completed);

constexpr int HOLD_EM_MIN_UNPLACED = 2;
constexpr int CHARISMA_BASE_CHANCE = 10;
constexpr int SLEEPING_PILLS_BASE_CHANCE = 50;
constexpr int TILE_MAD_VULNERABLE = 3;
constexpr int TILE_BATH_SPONGE = 1;
constexpr int TILE_HARD_WORK_WEAK = 2;
constexpr int CELL_BLEEDING_VULNERABLE_AMOUNT = 1;
constexpr int DEBUG_MOVE_COUNT = 8;
constexpr int DEBUG_PIECE_MOD_COUNT = 7;
constexpr int DEBUG_CELL_MOD_COUNT = 9;
constexpr int DEBUG_TILE_MOD_COUNT = 14;
constexpr int DEBUG_HEAL_PERCENT = 25;
constexpr int DEBUG_BLOCK_AMOUNT = 30;
constexpr int DEBUG_SUMMON_HP = 100;
constexpr int DEBUG_SUMMON_DAMAGE = 30;
constexpr int EFFECT_TOOLTIP_FONT_SIZE = 18;
constexpr int EFFECT_TOOLTIP_LINE_HEIGHT = 24;
constexpr int EFFECT_TOOLTIP_WIDTH = 560;
constexpr int EFFECT_TOOLTIP_PADDING = 14;
constexpr int EFFECT_TOOLTIP_MOUSE_GAP = 18;
constexpr int EFFECT_TOOLTIP_SCREEN_MARGIN = 12;
constexpr int ASCENSION_ENEMY_HP_LEVEL = 1;
constexpr int ASCENSION_ENEMY_HP_PERCENT = 10;
constexpr int ASCENSION_ENEMY_DAMAGE_LEVEL = 2;
constexpr int ASCENSION_ENEMY_DAMAGE_PERCENT = 10;
constexpr int ASCENSION_START_BLOCK_LEVEL = 5;
constexpr int ASCENSION_START_BLOCK = 100;
constexpr int ASCENSION_START_RAGE_LEVEL = 8;
constexpr float SCORE_CELL_ANIMATION_SECONDS = 0.09f;
constexpr float SCORE_ANIMATION_MIN_SECONDS = 0.5f;

inline Texture2D enemyTexture(const std::string& id) {
    static std::map<std::string, Texture2D> textures;
    if (textures.contains(id)) return textures[id];
    std::string path = "assets/enemies/" + id + ".png";
    Texture2D texture{};
    if (FileExists(path.c_str())) {
        texture = LoadTexture(path.c_str());
        SetTextureFilter(texture, TEXTURE_FILTER_POINT);
    }
    textures[id] = texture;
    return texture;
}

#include "reward_scene.cpp"
class FightResultScene : public Scene {
    Game& game;
    bool victory;
    bool boss;
    bool elite;
public:
    FightResultScene(Game& game, bool victory, bool boss, bool elite) : game(game), victory(victory), boss(boss), elite(elite) {}
    void update(Scenes& scenes) override {
        if (IsKeyPressed(KEY_ENTER) || clicked(RESULT_BUTTON)) {
            bool finalBoss = victory && boss && game.currentAct == MAX_ACTS;
            if (victory && (elite || boss)) {
                std::string relic = game.randomRelicId();
                if (!relic.empty()) game.addRelic(relic);
            }
            if (!victory || finalBoss) {
                if (finalBoss) unlockAscension(game.ascension);
                scenes.push(createRunSummaryScene(game, victory));
                scenes.pop();
                return;
            }
            if (victory && boss && game.currentAct < MAX_ACTS) game.advanceAct();
            scenes.push(std::make_unique<FightRewardScene>(game));
            scenes.pop();
        }
    }
    void draw() const override {
        const char* message = boss && victory ? (game.currentAct < MAX_ACTS ? "Act cleared" : "Run won") : victory ? (elite ? "Elite defeated" : "Fight won!") : "Fight lost";
        DrawText(message, RESULT_TEXT_X, RESULT_TEXT_Y, 60, WHITE);
        drawButton(RESULT_BUTTON, "Continue", DARKGREEN);
    }
};

class BoardScene : public Scene {
    Game& game;
    Combat combat;
    bool bossFight;
    bool eliteFight;
    bool finished = false;
    int dragged = 0;                   // piece id, 0 = nothin
    int pendingAttack = 0;
    int debugTarget = 0;
    int debugMove = 0;
    bool pendingHoldUnplaced = false;
    bool debugVisible = false;
    bool scoringAnimation = false;
    float scoreElapsed = 0;
    ScoreResult stagedScore;

    int randomLivingEnemy() {
        std::vector<int> alive;
        for (int i = 0; i < static_cast<int>(combat.enemies.size()); ++i)
            if (combat.enemies[i].hp > 0) alive.push_back(i);
        if (alive.empty()) return -1;
        std::uniform_int_distribution<int> pick(0, static_cast<int>(alive.size()) - 1);
        return alive[pick(game.rng)];
    }
    bool pieceIsMagicFamily(int id) const {
        const Piece* piece = game.find(id);
        if (!piece || piece->mod != PieceMod::MagicFamily || piece->cells.empty()) return false;
        return std::all_of(piece->cells.begin(), piece->cells.end(), [](const Cell& cell) { return cell.mod != SquareMod::None; });
    }
    int effectChance(int pieceId, int chance) const {
        if (pieceIsMagicFamily(pieceId)) chance *= MAGIC_FAMILY_NUMBER_MULTIPLIER;
        const Piece* piece = game.find(pieceId);
        if (piece && piece->mod == PieceMod::LazyGenius)
            return static_cast<int>(std::floor(chance * LAZY_GENIUS_NUMBER_MULTIPLIER + 0.5f));
        return chance;
    }
    bool chance(int percent) {
        std::uniform_int_distribution<int> roll(1, 100);
        return roll(game.rng) <= percent;
    }
    void applyScoringEffects();
    void updateDebugControls(Scenes& scenes, Vector2 mouse);

    std::string tileDescription(TileEffect effect) const;
    std::string pieceDescription(PieceMod effect) const;
    std::string cellDescription(SquareMod effect) const;
    std::string statusDescription(StatusType type) const;
    std::vector<std::string> enemyHoverLabels(const Enemy& enemy) const;
    std::vector<std::string> hoveredEffectLabels() const;
    void drawEffectTooltip() const;

    void finishTurn(Scenes& scenes) {
        bool notThat = combat.notThatNextTurn;
        int drawLess = combat.drawLessNextTurn;
        combat.drawLessNextTurn = 0;
        game.endTurn(pendingHoldUnplaced, drawLess);
        pendingHoldUnplaced = false;
        if (notThat && !game.hand.empty()) {
            std::uniform_int_distribution<int> pick(0, static_cast<int>(game.hand.size()) - 1);
            game.hand[pick(game.rng)].cannotPlaceThisTurn = true;
        }
        combat.notThatNextTurn = false;
        layoutHand();
        if (combat.won()) {
            finished = true;
            scenes.push(std::make_unique<FightResultScene>(game, true, bossFight, eliteFight));
        } else if (combat.turn >= CRIPPLING_DOOM_TURN) {
            finished = true;
            scenes.push(std::make_unique<FightResultScene>(game, false, bossFight, eliteFight));
        }
    }
    void resolveEnemyTurn(Scenes& scenes) {
        game.board.clearTemporaryTileEffects();
        combat.noRotateNextTurn = false;
        int hpBefore = game.hp;
        combat.enemyTurn(game.hp, game.board, game.hand, game.rng, game.effectsEnabled, game.relicValue("warm_cloak"));
        if (game.hp < hpBefore && game.hasRelic("emergency_kit") && !game.emergencyKitUsed) {
            game.hp = std::min(HEAL_BASE_HP, game.hp + game.relicValue("emergency_kit"));
            game.emergencyKitUsed = true;
        }
        if (game.hp <= 0 && game.hasRelic("second_wind") && !game.secondWindUsed) {
            game.hp = 1;
            game.secondWindUsed = true;
        }
        if (game.hp <= 0) {
            finished = true;
            scenes.push(std::make_unique<FightResultScene>(game, false, bossFight, eliteFight));
            return;
        }
        finishTurn(scenes);
    }
    void endTurn(Scenes& scenes) {
        bool effectsEnabled = game.effectsEnabled;
        stagedScore = calculateScore(game.board, &game.rng, effectsEnabled, &game.relics, combat.turn, &game.relicData);
        scoreElapsed = 0;
        scoringAnimation = true;
        (void)scenes;
    }
    void resolveScore(Scenes& scenes, const ScoreResult& score) {
        bool effectsEnabled = game.effectsEnabled;
        if (effectsEnabled) applyScoringEffects();
        int unplaced = 0;
        for (const Piece& piece : game.hand) if (!game.board.has(piece.id)) ++unplaced;
        pendingHoldUnplaced = effectsEnabled && score.holdUnplaced && unplaced >= HOLD_EM_MIN_UNPLACED;
        if (game.hasRelic("piggy_bank")) game.money += std::min(unplaced, game.relicValue("piggy_bank"));
        if (game.hasRelic("scrap_dealer")) game.money += std::min(unplaced, game.relicValue("scrap_dealer"));
        if (game.hasRelic("steady_income")) game.money += game.relicValue("steady_income");
        if (game.hasRelic("drafting_fee") && score.fullRows == 0) game.money += game.relicValue("drafting_fee");
        game.damagePlayer(game.hasRelic("thick_skin") ? 0 : score.thornsDamage);
        int incoming = combat.incoming(game.relicValue("warm_cloak"));
        game.effectsEnabled = true;
        game.damagePlayer(std::max(0, incoming - score.score));
        pendingAttack = std::max(0, score.score - incoming);
        if (game.hp <= 0) {
            finished = true;
            scenes.push(std::make_unique<FightResultScene>(game, false, bossFight, eliteFight));
        } else if (pendingAttack > 0) {
            int onlyLivingEnemy = -1;
            int livingEnemies = 0;
            for (int i = 0; i < static_cast<int>(combat.enemies.size()); ++i) {
                if (combat.enemies[i].hp > 0) { onlyLivingEnemy = i; ++livingEnemies; }
            }
            if (livingEnemies == 1) {
                combat.damageEnemy(onlyLivingEnemy, pendingAttack);
                pendingAttack = 0;
                resolveEnemyTurn(scenes);
            }
        } else {
            game.effectsEnabled = true;
            resolveEnemyTurn(scenes);
        }
    }
    void applyAttack(Scenes& scenes, int target, bool split) {
        if (split) combat.splitDamage(pendingAttack);
        else combat.damageEnemy(target, pendingAttack);
        pendingAttack = 0;
        resolveEnemyTurn(scenes);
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
    void start(bool boss = false, bool elite = false) {
        game.startFight();
        bossFight = boss;
        eliteFight = elite;
        combat.enemies.clear();
        for (const std::string& id : game.chooseFight(bossFight, eliteFight)) {
            Enemy enemy = game.enemyData.makeEnemy(id, game.rng);
            if (game.ascension >= ASCENSION_ENEMY_HP_LEVEL) {
                enemy.maxHp = (enemy.maxHp * (100 + ASCENSION_ENEMY_HP_PERCENT) + 99) / 100;
                enemy.hp = enemy.maxHp;
            }
            if (game.ascension >= ASCENSION_ENEMY_DAMAGE_LEVEL)
                enemy.damage = (enemy.damage * (100 + ASCENSION_ENEMY_DAMAGE_PERCENT) + 99) / 100;
            if (game.ascension >= ASCENSION_START_BLOCK_LEVEL) enemy.apply(StatusType::Block, ASCENSION_START_BLOCK);
            if (game.ascension >= ASCENSION_START_RAGE_LEVEL) enemy.apply(StatusType::Enraged);
            combat.enemies.push_back(std::move(enemy));
        }
        if (game.hasRelic("field_rations")) game.hp = std::min(HEAL_BASE_HP, game.hp + game.relicValue("field_rations"));
        if (game.hasRelic("relic_tarnished_badge")) game.hp = std::min(HEAL_BASE_HP, game.hp + game.relicValue("relic_tarnished_badge"));
        if (game.hasRelic("elite_memento")) game.money += game.relicValue("elite_memento");
        combat.turn = 0;
        combat.notThatNextTurn = false;
        combat.drawLessNextTurn = 0;
        combat.noRotateNextTurn = false;
        dragged = 0;
        layoutHand();
    }

public:
    BoardScene(Game& game, bool boss = false, bool elite = false) : game(game), bossFight(boss), eliteFight(elite) { start(boss, elite); }

    void resume() override { if (!finished) layoutHand(); }

    void update(Scenes& scenes) override {
        if (finished) { scenes.pop(); return; }
        if (scoringAnimation) {
            if (IsKeyPressed(KEY_ESCAPE)) { scenes.push(createPauseScene(game)); return; }
            float duration = std::max(SCORE_ANIMATION_MIN_SECONDS, stagedScore.cells.size() * SCORE_CELL_ANIMATION_SECONDS);
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsKeyPressed(KEY_ENTER)) scoreElapsed = duration;
            else scoreElapsed += GetFrameTime() * animationSpeedMultiplier();
            if (scoreElapsed >= duration) { scoringAnimation = false; resolveScore(scenes, stagedScore); }
            return;
        }
        if (IsKeyPressed(KEY_ESCAPE)) { scenes.push(createPauseScene(game)); return; }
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
            if (p.id != dragged) p.animate(0.25f * animationSpeedMultiplier());

        if (!dragged) {
            if (IsKeyPressed(KEY_D) || clicked(DECK_VIEW_BUTTON)) {
                scenes.push(std::make_unique<DeckViewerScene>(game));
                return;
            }
            if (IsKeyPressed(KEY_G) || clicked(RELIC_VIEW_BUTTON)) {
                scenes.push(std::make_unique<RelicViewerScene>(game));
                return;
            }
            if (IsKeyPressed(KEY_ENTER) || clicked(END_TURN_BUTTON)) { endTurn(scenes); return; }
            if (IsKeyPressed(KEY_F1)) debugVisible = !debugVisible;
            if (debugVisible) updateDebugControls(scenes, mouse);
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

        if (!combat.noRotateNextTurn && IsKeyPressed(KEY_R)) p->rotate();
        if (!combat.noRotateNextTurn && IsKeyPressed(KEY_F)) {
            p->flip();
            p->relicBonusChips += game.relicValue("mirror") + game.relicValue("relic_mirror_shard");
        }
        p->follow(mouse, BOARD_SQUARE);

        if (!IsMouseButtonReleased(MOUSE_BUTTON_LEFT)) return;
        dragged = 0;

        Vector2 o = game.board.origin();
        GridPos at = p->dropCell(mouse, o, BOARD_SQUARE);
        if (game.board.canPlace(*p, at, game.effectsEnabled)) {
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
        ScoreResult score = calculateScore(game.board, nullptr, game.effectsEnabled, &game.relics, combat.turn, &game.relicData);
        DrawText(TextFormat("%d x %d = %d", score.chips, score.multiplier, score.score), 55, 270, 28, WHITE);
        DrawText("R rotate  F flip  Enter end turn", 55, 370, 20, GRAY);
        if (debugVisible) {
            DrawText("DEBUG (F1 hides)", 55, 420, 18, YELLOW);
            DrawText("J target  3 Vuln  4 Weak  5 Block  6 Rage", 55, 445, 18, GRAY);
            DrawText("7 Sleep  8 Charm  9 Sponge  0 Cleanse", 55, 470, 18, GRAY);
            DrawText("P piece effect  C cell effect  T tile effect", 55, 495, 17, GRAY);
            DrawText("U move  Y target mode  O No Tax", 55, 520, 17, GRAY);
        } else DrawText("F1 debug", 55, 430, 18, GRAY);
        drawButton(DECK_VIEW_BUTTON, "Deck (D)", DARKBLUE);
        drawButton(RELIC_VIEW_BUTTON, TextFormat("Relics (G): %d", static_cast<int>(game.relics.size())), PURPLE);
        if (!game.effectsEnabled) DrawText("Effects disabled next turn", 55, 565, 18, ORANGE);
        drawButton(END_TURN_BUTTON, "End turn", DARKGREEN);
        DrawText(bossFight ? "Boss" : "Fight", 480, 25, 28, GRAY);
        for (size_t i = 0; i < combat.enemies.size(); ++i) {
            Rectangle box{ ENEMY_START_X + static_cast<float>(i) * (ENEMY_BOX_W + ENEMY_GAP), ENEMY_START_Y, ENEMY_BOX_W, ENEMY_BOX_H };
            DrawRectangleRec(box, combat.enemies[i].hp > 0 ? DARKGRAY : BLACK);
            DrawRectangleLinesEx(box, 3, combat.enemies[i].hp > 0 ? WHITE : GRAY);
            Texture2D portrait = enemyTexture(combat.enemies[i].name);
            Rectangle portraitBox{box.x + 12, box.y + 40, 100, 100};
            if (portrait.id != 0) {
                Rectangle source{0, 0, static_cast<float>(portrait.width), static_cast<float>(portrait.height)};
                DrawTexturePro(portrait, source, portraitBox, {0,0}, 0, WHITE);
            } else {
                DrawRectangleRec(portraitBox, GRAY);
                DrawText(TextFormat("%c", static_cast<int>(combat.enemies[i].name.empty() ? '?' : combat.enemies[i].name[0])),
                         static_cast<int>(portraitBox.x + 30), static_cast<int>(portraitBox.y + 25), 48, BLACK);
            }
            DrawText(TextFormat("%s", combat.enemies[i].name.c_str()), static_cast<int>(box.x + 125), static_cast<int>(box.y + 20), 21, WHITE);
            DrawText(TextFormat("HP: %d", combat.enemies[i].hp), static_cast<int>(box.x + 125), static_cast<int>(box.y + 75), 24, WHITE);
            if (combat.enemies[i].has(StatusType::Tricky))
                DrawText("Next: ???", static_cast<int>(box.x + 125), static_cast<int>(box.y + 115), 18, WHITE);
            else
                DrawText(TextFormat("Next: %s %d", combat.enemies[i].intentionLabel(), combat.enemies[i].nextMoveAmount()), static_cast<int>(box.x + 125), static_cast<int>(box.y + 115), 18, WHITE);
            const Enemy& enemy = combat.enemies[i];
            std::string statusText;
            for (const Status& status : enemy.statuses) {
                if (!statusText.empty()) statusText += "  ";
                statusText += status.label();
                if (!status.isOnOff()) statusText += ":" + std::to_string(status.amount);
            }
            if (!statusText.empty()) DrawText(statusText.c_str(), static_cast<int>(box.x + 15), static_cast<int>(box.y + 165), 14, YELLOW);
        }
        DrawText(TextFormat("Incoming: %d", combat.incoming(game.relicValue("warm_cloak"))), 1480, 25, 24, ORANGE);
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
        Vector2 boardOrigin = game.board.origin();
        for (int y = 0; y < game.board.size; ++y) for (int x = 0; x < game.board.size; ++x) {
            int count = game.board.grid[y][x].cellCount();
            if (count < 2) continue;
            int markerX = static_cast<int>(boardOrigin.x + x * BOARD_SQUARE + BOARD_SQUARE - 22);
            int markerY = static_cast<int>(boardOrigin.y + y * BOARD_SQUARE + 22);
            DrawCircle(markerX, markerY, 12, BLACK);
            DrawText(TextFormat("%d", count), markerX - 6, markerY - 9, 18, WHITE);
        }
        if (scoringAnimation) {
            float duration = std::max(SCORE_ANIMATION_MIN_SECONDS, stagedScore.cells.size() * SCORE_CELL_ANIMATION_SECONDS);
            int visibleCells = std::min(static_cast<int>(stagedScore.cells.size()),
                static_cast<int>(scoreElapsed / duration * stagedScore.cells.size()) + 1);
            for (int i = 0; i < visibleCells; ++i) {
                const ScoredCell& cell = stagedScore.cells[i];
                float cellX = boardOrigin.x + (cell.at.x + 0.5f) * BOARD_SQUARE;
                float cellY = boardOrigin.y + (cell.at.y + 0.5f) * BOARD_SQUARE;
                DrawCircle(static_cast<int>(cellX), static_cast<int>(cellY), 17, Fade(BLACK, 0.7f));
                DrawText(TextFormat("%d", cell.chips), static_cast<int>(cellX - 12), static_cast<int>(cellY - 10), 20, WHITE);
            }
            DrawText("Scoring... click or press Enter to skip", 650, 310, 28, WHITE);
        }
        drawEffectTooltip();
    }
};


#include "effect_rules.cpp"


#include "effect_tooltips.cpp"


#include "debug_controls.cpp"

