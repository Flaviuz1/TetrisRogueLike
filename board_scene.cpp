#pragma once
// The main screen: drag pieces from your hand onto the board.
#include "game.cpp"
#include "scoring.cpp"
#include "lab_scene.cpp"
#include "scene.cpp"
#include "combat.cpp"
#include <unordered_set>

constexpr int HOLD_EM_MIN_UNPLACED = 2;
constexpr int CHARISMA_BASE_CHANCE = 10;
constexpr int SLEEPING_PILLS_BASE_CHANCE = 50;
constexpr int TILE_MAD_VULNERABLE = 3;
constexpr int TILE_BATH_SPONGE = 1;
constexpr int TILE_HARD_WORK_WEAK = 2;
constexpr int CELL_BLEEDING_VULNERABLE_AMOUNT = 1;
constexpr int DEBUG_MOVE_COUNT = 8;
constexpr int DEBUG_PIECE_MOD_COUNT = 7;
constexpr int DEBUG_CELL_MOD_COUNT = 7;
constexpr int DEBUG_TILE_MOD_COUNT = 13;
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

enum class RewardKind { Cell, Piece, Tile };
struct RewardEffect { RewardKind kind; int value; const char* name; };

class FightRewardScene : public Scene {
    Game& game;
    std::vector<RewardEffect> options{
        {RewardKind::Cell, (int)SquareMod::Strong, "Strong cell"},
        {RewardKind::Cell, (int)SquareMod::BleedingEdge, "Bleeding Edge cell"},
        {RewardKind::Piece, (int)PieceMod::United, "United piece"},
        {RewardKind::Piece, (int)PieceMod::NoTax, "No Tax piece"},
        {RewardKind::Tile, (int)TileEffect::Buff, "Buff tile"},
        {RewardKind::Tile, (int)TileEffect::Excel, "Excel tile"}
    };
    std::array<bool, 6> selected{};
    int picked = 0;
    bool granted = false;
    bool event = false;

    void grant(const RewardEffect& effect) {
        std::vector<Piece*> pieces;
        for (auto& p : game.drawPile) pieces.push_back(&p);
        for (auto& p : game.hand) pieces.push_back(&p);
        for (auto& p : game.discard) pieces.push_back(&p);
        std::vector<int> targets;
        if (effect.kind == RewardKind::Cell) {
            for (int i = 0; i < (int)pieces.size(); ++i)
                for (int c = 0; c < (int)pieces[i]->cells.size(); ++c)
                    if (pieces[i]->cells[c].mod == SquareMod::None) targets.push_back(i * 100 + c);
            if (targets.empty()) return;
            int choice = targets[std::uniform_int_distribution<int>(0, (int)targets.size()-1)(game.rng)];
            pieces[choice / 100]->cells[choice % 100].mod = (SquareMod)effect.value;
        } else if (effect.kind == RewardKind::Piece) {
            for (int i = 0; i < (int)pieces.size(); ++i) if (pieces[i]->mod == PieceMod::None) targets.push_back(i);
            if (targets.empty()) return;
            (*pieces[targets[std::uniform_int_distribution<int>(0, (int)targets.size()-1)(game.rng)] ]).mod = (PieceMod)effect.value;
        } else {
            game.tileUpgrades.push_back((TileEffect)effect.value);
        }
    }
public:
    explicit FightRewardScene(Game& game, bool eventChoice = false) : game(game), event(eventChoice) {
        if (event) {
            int category = std::uniform_int_distribution<int>(0, 2)(game.rng);
            RewardKind kind = (RewardKind)category;
            std::vector<RewardEffect> pool = kind == RewardKind::Cell ? std::vector<RewardEffect>{
                {kind, (int)SquareMod::Strong, "Strong cell"}, {kind, (int)SquareMod::TeamPlayer, "Team Player cell"},
                {kind, (int)SquareMod::BleedingEdge, "Bleeding Edge cell"}, {kind, (int)SquareMod::PackOf6, "Pack Of 6 cell"},
                {kind, (int)SquareMod::Charisma, "Charisma cell"}, {kind, (int)SquareMod::SleepingPills, "Sleeping Pills cell"}}
                : kind == RewardKind::Piece ? std::vector<RewardEffect>{
                {kind, (int)PieceMod::MagicFamily, "Magic Family piece"}, {kind, (int)PieceMod::United, "United piece"},
                {kind, (int)PieceMod::LazyGenius, "Lazy Genius piece"}, {kind, (int)PieceMod::NoTax, "No Tax piece"},
                {kind, (int)PieceMod::Vodka, "Vodka piece"}, {kind, (int)PieceMod::Bribe, "Bribe piece"}}
                : std::vector<RewardEffect>{
                {kind, (int)TileEffect::Buff, "Buff tile"}, {kind, (int)TileEffect::Claustrophobic, "Claustrophobic tile"},
                {kind, (int)TileEffect::Excel, "Excel tile"}, {kind, (int)TileEffect::HoldEm, "Hold'em tile"},
                {kind, (int)TileEffect::BigBoy, "Big Boy tile"}, {kind, (int)TileEffect::Mad, "Mad tile"}};
            std::shuffle(pool.begin(), pool.end(), game.rng);
            options.assign(pool.begin(), pool.begin() + std::min<size_t>(3, pool.size()));
        } else game.money += 25;
    }
    void update(Scenes& scenes) override {
        int required = event ? 1 : 2;
        for (int i = 0; i < (int)options.size(); ++i) {
            Rectangle row{520, 190.0f + i * 92.0f, 760, 72};
            if (clicked(row)) {
                if (selected[i]) { selected[i] = false; --picked; }
                else if (picked < required) { selected[i] = true; ++picked; }
            }
        }
        if (picked == required && (IsKeyPressed(KEY_ENTER) || clicked({820, 810, 220, 60}))) {
            if (!granted) { for (int i = 0; i < (int)options.size(); ++i) if (selected[i]) grant(options[i]); granted = true; }
            scenes.pop();
        }
    }
    void draw() const override {
        DrawText(event ? "Event: choose 1 effect" : "Fight reward: $25 and choose 2 effects", 500, 90, 38, WHITE);
        for (int i = 0; i < (int)options.size(); ++i) {
            Rectangle row{520, 190.0f + i * 92.0f, 760, 72};
            DrawRectangleRec(row, selected[i] ? DARKGREEN : DARKBLUE);
            DrawRectangleLinesEx(row, 2, WHITE);
            DrawText(options[i].name, 550, (int)row.y + 20, 28, WHITE);
        }
        DrawText(TextFormat("Selected %d / %d", picked, event ? 1 : 2), 780, 770, 26, YELLOW);
        drawButton({820, 810, 220, 60}, event ? "Take effect" : "Take rewards", picked == (event ? 1 : 2) ? DARKGREEN : DARKGRAY);
    }
};

class FightResultScene : public Scene {
    Game& game;
    bool victory;
    bool boss;
public:
    FightResultScene(Game& game, bool victory, bool boss) : game(game), victory(victory), boss(boss) {}
    void update(Scenes& scenes) override {
        if (IsKeyPressed(KEY_ENTER) || clicked(RESULT_BUTTON)) {
            if (!victory || boss) game.newRun(CLASSIC_DECK);
            else scenes.push(std::make_unique<FightRewardScene>(game));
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
    int debugTarget = 0;
    int debugMove = 0;
    bool pendingHoldUnplaced = false;

    int randomLivingEnemy() {
        std::vector<int> alive;
        for (int i = 0; i < static_cast<int>(combat.enemies.size()); ++i)
            if (combat.enemies[i].hp > 0) alive.push_back(i);
        if (alive.empty()) return -1;
        std::uniform_int_distribution<int> pick(0, static_cast<int>(alive.size()) - 1);
        return alive[pick(game.rng)];
    }
    bool pieceIsMagicFamily(int id) const {
        int cells = 0, effected = 0;
        PieceMod mod = PieceMod::None;
        for (int y = 0; y < game.board.size; ++y) for (int x = 0; x < game.board.size; ++x) {
            const Slot& slot = game.board.grid[y][x];
            if (slot.pieceId != id) continue;
            ++cells;
            if (slot.mod != SquareMod::None) ++effected;
            mod = slot.pieceMod;
        }
        return cells > 0 && cells == effected && mod == PieceMod::MagicFamily;
    }
    int effectChance(int pieceId, int chance) const {
        if (pieceIsMagicFamily(pieceId)) chance *= MAGIC_FAMILY_NUMBER_MULTIPLIER;
        for (int y = 0; y < game.board.size; ++y) for (int x = 0; x < game.board.size; ++x)
            if (game.board.grid[y][x].pieceId == pieceId && game.board.grid[y][x].pieceMod == PieceMod::LazyGenius)
                return static_cast<int>(std::floor(chance * LAZY_GENIUS_NUMBER_MULTIPLIER + 0.5f));
        return chance;
    }
    bool chance(int percent) {
        std::uniform_int_distribution<int> roll(1, 100);
        return roll(game.rng) <= percent;
    }
    void applyScoringEffects() {
        bool cleanseAll = false;
        std::unordered_set<int> vodkaPieces;
        std::unordered_set<int> bribePieces;
        for (int y = 0; y < game.board.size; ++y) for (int x = 0; x < game.board.size; ++x) {
            const Slot& slot = game.board.grid[y][x];
            if (!slot.pieceId) continue;
            if (slot.tileEffect != TileEffect::Cancel && slot.mod == SquareMod::PackOf6) cleanseAll = true;
            if (slot.pieceMod == PieceMod::Vodka) vodkaPieces.insert(slot.pieceId);
            if (slot.pieceMod == PieceMod::Bribe) bribePieces.insert(slot.pieceId);
        }
        if (cleanseAll) for (int i = 0; i < static_cast<int>(combat.enemies.size()); ++i) combat.cleanse(i);
        for (int id : vodkaPieces) {
            int target = randomLivingEnemy();
            if (target >= 0) combat.cleanse(target);
        }

        std::vector<std::pair<StatusType, int>> spongeStatuses;
        for (int id : bribePieces) {
            int target = randomLivingEnemy();
            if (target >= 0) combat.addStatus(target, StatusType::Traitor);
        }
        for (int y = 0; y < game.board.size; ++y) for (int x = 0; x < game.board.size; ++x) {
            const Slot& slot = game.board.grid[y][x];
            if (!slot.pieceId) continue;
            bool canceled = slot.tileEffect == TileEffect::Cancel;
            if (!canceled) {
                if (slot.mod == SquareMod::BleedingEdge) {
                    int amount = effectChance(slot.pieceId, CELL_BLEEDING_VULNERABLE_AMOUNT);
                    for (int i = 0; i < static_cast<int>(combat.enemies.size()); ++i)
                        if (combat.enemies[i].hp > 0) combat.addStatus(i, StatusType::Vulnerable, amount);
                } else if (slot.mod == SquareMod::Charisma && chance(effectChance(slot.pieceId, CHARISMA_BASE_CHANCE))) {
                    int target = randomLivingEnemy();
                    if (target >= 0) combat.addStatus(target, StatusType::Charmed);
                } else if (slot.mod == SquareMod::SleepingPills && chance(effectChance(slot.pieceId, SLEEPING_PILLS_BASE_CHANCE))) {
                    int target = randomLivingEnemy();
                    if (target >= 0) combat.addStatus(target, StatusType::Sleep);
                }
            }
            if (slot.tileEffect == TileEffect::Mad) {
                int target = randomLivingEnemy();
                if (target >= 0) combat.addStatus(target, StatusType::Vulnerable, TILE_MAD_VULNERABLE);
            } else if (slot.tileEffect == TileEffect::Bath) spongeStatuses.push_back({StatusType::Sponge, TILE_BATH_SPONGE});
            else if (slot.tileEffect == TileEffect::HardWork) {
                int target = randomLivingEnemy();
                if (target >= 0) combat.addStatus(target, StatusType::Weak, TILE_HARD_WORK_WEAK);
            }
        }
        for (const auto& [status, amount] : spongeStatuses)
            for (int i = 0; i < static_cast<int>(combat.enemies.size()); ++i)
                if (combat.enemies[i].hp > 0) combat.addStatus(i, status, amount);
    }

    std::string tileDescription(TileEffect effect) const {
        switch (effect) {
        case TileEffect::None: return {};
        case TileEffect::Buff: return "Tile - Buff: doubles the covering piece's chips.";
        case TileEffect::Claustrophobic: return "Tile - Claustrophobic: when all four neighbours are filled, this adds +2 mult if filled or +5 if empty.";
        case TileEffect::Excel: return "Tile - Excel: adds +1 mult for one full line through this tile, or +3 if its row and column are both full.";
        case TileEffect::HoldEm: return "Tile - Hold'em: if covered while at least two pieces are unplaced, keep the unplaced pieces and draw the normal amount.";
        case TileEffect::BigBoy: return "Tile - Big Boy: adds +1 mult for every four cells in the covering piece.";
        case TileEffect::Mad: return "Tile - Mad: gives 3 Vulnerable to a random living enemy when covered.";
        case TileEffect::Bath: return "Tile - Bath: gives 1 Sponge to all enemies when covered.";
        case TileEffect::HardWork: return "Tile - Hard Work: gives 2 Weak to a random living enemy when covered.";
        case TileEffect::Block: return "Tile - Block: pieces cannot be placed on this tile for this turn.";
        case TileEffect::Debuff: return "Tile - Debuff: the covering piece scores half chips for this turn.";
        case TileEffect::MassiveDebuff: return "Tile - Massive Debuff: the covering piece scores no chips, but its effects still trigger.";
        case TileEffect::Cancel: return "Tile - Cancel: the covering cell's effect does not trigger.";
        case TileEffect::Thorns: return "Tile - Thorns: costs the player 20 HP when covered at turn end.";
        }
        return {};
    }
    std::string pieceDescription(PieceMod effect) const {
        switch (effect) {
        case PieceMod::None: return {};
        case PieceMod::MagicFamily: return "Piece - Magic Family: if every cell has an effect, doubles numeric cell effects. Yes/no effects and Couple are unchanged.";
        case PieceMod::United: return "Piece - United: adds 25% chips to this piece.";
        case PieceMod::LazyGenius: return "Piece - Lazy Genius: scores 0 chips; numeric effects on its cells are multiplied by 1.5.";
        case PieceMod::Wordle: return "Piece - Wordle: a horizontal straight five rolls once per cell: 70% nothing, 25% +3 chips, 5% +1 mult.";
        case PieceMod::NoTax: return "Piece - No Tax: draws one extra piece when this piece is drawn.";
        case PieceMod::Vodka: return "Piece - Vodka: cleanses a random enemy when scored.";
        case PieceMod::Bribe: return "Piece - Bribe: gives Traitor to a random enemy when scored.";
        }
        return {};
    }
    std::string cellDescription(SquareMod effect) const {
        switch (effect) {
        case SquareMod::None: return {};
        case SquareMod::Strong: return "Cell - Strong: doubles this cell's chips.";
        case SquareMod::TeamPlayer: return "Cell - Team Player: this cell scores 0; orthogonally adjacent cells of the same piece score double.";
        case SquareMod::Couple: return "Cell - Couple: two adjacent Couple cells count as one couple. Each pair of couples adds n*(n-1) mult.";
        case SquareMod::Charisma: return "Cell - Charisma: 10% chance to Charm a random living enemy when scored.";
        case SquareMod::BleedingEdge: return "Cell - Bleeding Edge: gives 1 Vulnerable to every living enemy when scored.";
        case SquareMod::SleepingPills: return "Cell - Sleeping Pills: 50% chance to Sleep a random living enemy when scored.";
        case SquareMod::PackOf6: return "Cell - Pack of 6: cleanses all enemy buffs when scored.";
        }
        return {};
    }
    std::string statusDescription(StatusType type) const {
        switch (type) {
        case StatusType::Enraged: return "Enraged: damage is multiplied by 1 + 0.5 times its amount for the whole fight.";
        case StatusType::Block: return "Block: absorbs damage before HP and is removed after the player's next attack.";
        case StatusType::Piercing: return "Piercing: the next attack is unblockable and ignores the combined attack total.";
        case StatusType::Tricky: return "Tricky: hides this enemy's next intention.";
        case StatusType::Vulnerable: return "Vulnerable: this enemy takes 50% more damage. Its amount ticks down by 1 each turn.";
        case StatusType::Weak: return "Weak: this enemy deals 50% less damage. Its amount ticks down by 1 each turn.";
        case StatusType::Sponge: return "Sponge: this enemy cannot receive new effects, healing, or Block. Existing statuses still tick.";
        case StatusType::Sleep: return "Sleep: skips the next move; that move remains queued for after Sleep ends.";
        case StatusType::Charmed: return "Charmed: attacks are spread over the other enemies (or itself if alone); healing goes to the player.";
        case StatusType::Traitor: return "Traitor: when this enemy dies, overkill is doubled and spread over the other enemies.";
        }
        return {};
    }
    std::vector<std::string> enemyHoverLabels(const Enemy& enemy) const {
        std::vector<std::string> labels;
        if (enemy.has(StatusType::Tricky)) {
            labels.push_back("Intention: hidden by Tricky.");
        } else if (enemy.moves.empty()) {
            labels.push_back("Intention - Attack: this enemy deals its shown damage to the player as part of the combined attack.");
        } else {
            const EnemyMove& move = enemy.moves[enemy.moveIndex % enemy.moves.size()];
            switch (move.type) {
            case EnemyMoveType::Attack:
                labels.push_back("Intention - Attack: this enemy deals its shown damage to the player as part of the combined attack.");
                break;
            case EnemyMoveType::Heal:
                labels.push_back(move.all ? "Intention - Heal: restores " + std::to_string(move.amount) + "% of each living enemy's max HP." :
                    "Intention - Heal: restores " + std::to_string(move.amount) + "% of one ally's max HP.");
                if (enemy.has(StatusType::Charmed)) labels.push_back("Because this enemy is Charmed, its heal goes to the player instead.");
                break;
            case EnemyMoveType::Block:
                labels.push_back(move.all ? "Intention - Block: gives " + std::to_string(move.amount) + " Block to all living enemies." :
                    "Intention - Block: gives " + std::to_string(move.amount) + " Block to itself.");
                labels.push_back(statusDescription(StatusType::Block));
                break;
            case EnemyMoveType::LovingMother:
                labels.push_back("Intention - Loving Mother: summons its configured ally if fewer than 3 enemies are alive.");
                break;
            case EnemyMoveType::WhateverItTakes:
                labels.push_back("Intention - Whatever It Takes: this enemy gains 1 Vulnerable, 1 Weak, and Piercing.");
                labels.push_back("Vulnerable (1): " + statusDescription(StatusType::Vulnerable));
                labels.push_back("Weak (1): " + statusDescription(StatusType::Weak));
                labels.push_back("Piercing: " + statusDescription(StatusType::Piercing));
                break;
            case EnemyMoveType::NotHere:
                labels.push_back("Intention - Not Here: blocks a random board tile for the next turn.");
                labels.push_back("Tile Block: pieces cannot be placed on that tile for the turn.");
                break;
            case EnemyMoveType::NotThat:
                labels.push_back("Intention - Not That: after the next draw, one random piece in hand cannot be placed and is discarded normally.");
                break;
            case EnemyMoveType::MaybeNextTime:
                labels.push_back("Intention - Maybe Next Time: piece, cell, and tile effects are disabled for the next turn.");
                break;
            }
        }
        for (const Status& status : enemy.statuses) {
            std::string active = "Active - ";
            active += status.label();
            if (!status.isOnOff()) active += " (" + std::to_string(status.amount) + ")";
            active += ": ";
            active += statusDescription(status.type);
            labels.push_back(std::move(active));
        }
        return labels;
    }
    std::vector<std::string> hoveredEffectLabels() const {
        std::vector<std::string> labels;
        Vector2 mouse = GetMousePosition();
        for (size_t i = 0; i < combat.enemies.size(); ++i) {
            Rectangle enemyBox{ENEMY_START_X + static_cast<float>(i) * (ENEMY_BOX_W + ENEMY_GAP), ENEMY_START_Y, ENEMY_BOX_W, ENEMY_BOX_H};
            if (CheckCollisionPointRec(mouse, enemyBox)) return enemyHoverLabels(combat.enemies[i]);
        }
        bool boardHovered = false;
        Vector2 origin = game.board.origin();
        int boardX = static_cast<int>(std::floor((mouse.x - origin.x) / BOARD_SQUARE));
        int boardY = static_cast<int>(std::floor((mouse.y - origin.y) / BOARD_SQUARE));
        boardHovered = boardX >= 0 && boardX < game.board.size && boardY >= 0 && boardY < game.board.size;
        if (boardHovered) {
            const Slot& slot = game.board.grid[boardY][boardX];
            if (slot.tileEffect != TileEffect::None) labels.push_back(tileDescription(slot.tileEffect));
            if (slot.pieceId != 0) {
                std::string piece = pieceDescription(slot.pieceMod);
                std::string cell = cellDescription(slot.mod);
                if (!piece.empty()) labels.push_back(std::move(piece));
                if (!cell.empty()) labels.push_back(std::move(cell));
            } else {
                for (auto it = game.hand.rbegin(); it != game.hand.rend(); ++it) {
                    if (!it->contains(mouse)) continue;
                    std::string piece = pieceDescription(it->mod);
                    if (!piece.empty()) labels.push_back(std::move(piece));
                    int localX = static_cast<int>(std::floor((mouse.x - it->pos.x) / it->size));
                    int localY = static_cast<int>(std::floor((mouse.y - it->pos.y) / it->size));
                    for (const Cell& cell : it->cells)
                        if (cell.x == localX && cell.y == localY) {
                            std::string description = cellDescription(cell.mod);
                            if (!description.empty()) labels.push_back(std::move(description));
                            break;
                        }
                    break;
                }
            }
        } else {
            for (auto it = game.hand.rbegin(); it != game.hand.rend(); ++it) {
                if (!it->contains(mouse)) continue;
                std::string piece = pieceDescription(it->mod);
                if (!piece.empty()) labels.push_back(std::move(piece));
                int localX = static_cast<int>(std::floor((mouse.x - it->pos.x) / it->size));
                int localY = static_cast<int>(std::floor((mouse.y - it->pos.y) / it->size));
                for (const Cell& cell : it->cells)
                    if (cell.x == localX && cell.y == localY) {
                        std::string description = cellDescription(cell.mod);
                        if (!description.empty()) labels.push_back(std::move(description));
                        break;
                    }
                break;
            }
        }
        if (!game.effectsEnabled) for (std::string& label : labels) label += " (inactive this turn)";
        return labels;
    }
    void drawEffectTooltip() const {
        std::vector<std::string> labels = hoveredEffectLabels();
        if (labels.empty()) return;
        std::vector<std::string> lines;
        int textWidth = EFFECT_TOOLTIP_WIDTH - EFFECT_TOOLTIP_PADDING * 2;
        for (const std::string& label : labels) {
            std::string line;
            size_t start = 0;
            while (start < label.size()) {
                size_t end = label.find(' ', start);
                if (end == std::string::npos) end = label.size();
                std::string word = label.substr(start, end - start);
                std::string proposed = line.empty() ? word : line + " " + word;
                if (!line.empty() && MeasureText(proposed.c_str(), EFFECT_TOOLTIP_FONT_SIZE) > textWidth) {
                    lines.push_back(line);
                    line = word;
                } else line = std::move(proposed);
                start = end + 1;
            }
            if (!line.empty()) lines.push_back(std::move(line));
        }
        int panelHeight = static_cast<int>(lines.size()) * EFFECT_TOOLTIP_LINE_HEIGHT + EFFECT_TOOLTIP_PADDING * 2;
        Vector2 mouse = GetMousePosition();
        float x = mouse.x + EFFECT_TOOLTIP_MOUSE_GAP;
        float y = mouse.y + EFFECT_TOOLTIP_MOUSE_GAP;
        if (x + EFFECT_TOOLTIP_WIDTH > SCREEN_W - EFFECT_TOOLTIP_SCREEN_MARGIN) x = mouse.x - EFFECT_TOOLTIP_WIDTH - EFFECT_TOOLTIP_MOUSE_GAP;
        if (y + panelHeight > SCREEN_H - EFFECT_TOOLTIP_SCREEN_MARGIN) y = SCREEN_H - panelHeight - EFFECT_TOOLTIP_SCREEN_MARGIN;
        x = std::max(static_cast<float>(EFFECT_TOOLTIP_SCREEN_MARGIN), x);
        y = std::max(static_cast<float>(EFFECT_TOOLTIP_SCREEN_MARGIN), y);
        Rectangle panel{x, y, static_cast<float>(EFFECT_TOOLTIP_WIDTH), static_cast<float>(panelHeight)};
        DrawRectangleRec(panel, Fade(BLACK, 0.94f));
        DrawRectangleLinesEx(panel, 2, GOLD);
        for (size_t i = 0; i < lines.size(); ++i)
            DrawText(lines[i].c_str(), static_cast<int>(x + EFFECT_TOOLTIP_PADDING), static_cast<int>(y + EFFECT_TOOLTIP_PADDING + i * EFFECT_TOOLTIP_LINE_HEIGHT), EFFECT_TOOLTIP_FONT_SIZE, WHITE);
    }

    void finishTurn(Scenes& scenes) {
        bool notThat = combat.notThatNextTurn;
        game.endTurn(pendingHoldUnplaced);
        pendingHoldUnplaced = false;
        if (notThat && !game.hand.empty()) {
            std::uniform_int_distribution<int> pick(0, static_cast<int>(game.hand.size()) - 1);
            game.hand[pick(game.rng)].cannotPlaceThisTurn = true;
        }
        combat.notThatNextTurn = false;
        layoutHand();
        if (combat.won()) {
            finished = true;
            scenes.push(std::make_unique<FightResultScene>(game, true, bossFight));
        } else if (combat.turn >= CRIPPLING_DOOM_TURN) {
            finished = true;
            scenes.push(std::make_unique<FightResultScene>(game, false, bossFight));
        }
    }
    void resolveEnemyTurn(Scenes& scenes) {
        game.board.clearTemporaryTileEffects();
        combat.enemyTurn(game.hp, game.board, game.hand, game.rng, game.effectsEnabled);
        if (game.hp <= 0) {
            finished = true;
            scenes.push(std::make_unique<FightResultScene>(game, false, bossFight));
            return;
        }
        finishTurn(scenes);
    }
    void endTurn(Scenes& scenes) {
        bool effectsEnabled = game.effectsEnabled;
        ScoreResult score = calculateScore(game.board, &game.rng, effectsEnabled);
        if (effectsEnabled) applyScoringEffects();
        int unplaced = 0;
        for (const Piece& piece : game.hand) if (!game.board.has(piece.id)) ++unplaced;
        pendingHoldUnplaced = effectsEnabled && score.holdUnplaced && unplaced >= HOLD_EM_MIN_UNPLACED;
        game.hp -= score.thornsDamage;
        int incoming = combat.incoming();
        game.effectsEnabled = true;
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
            // Temporary effect testing. J cycles the target enemy.
            if (IsKeyPressed(KEY_J) && !combat.enemies.empty()) debugTarget = (debugTarget + 1) % static_cast<int>(combat.enemies.size());
            if (IsKeyPressed(KEY_THREE)) combat.addStatus(debugTarget, StatusType::Vulnerable, 3);
            if (IsKeyPressed(KEY_FOUR)) combat.addStatus(debugTarget, StatusType::Weak, 3);
            if (IsKeyPressed(KEY_FIVE)) combat.addStatus(debugTarget, StatusType::Block, 50);
            if (IsKeyPressed(KEY_SIX)) combat.addStatus(debugTarget, StatusType::Enraged, 2);
            if (IsKeyPressed(KEY_SEVEN)) combat.addStatus(debugTarget, StatusType::Sleep);
            if (IsKeyPressed(KEY_EIGHT)) combat.addStatus(debugTarget, StatusType::Charmed);
            if (IsKeyPressed(KEY_NINE)) combat.addStatus(debugTarget, StatusType::Sponge, 2);
            if (IsKeyPressed(KEY_ZERO)) combat.cleanse(debugTarget);
            auto debugPiece = std::find_if(game.hand.begin(), game.hand.end(), [this](const Piece& piece) { return !game.board.has(piece.id); });
            if (IsKeyPressed(KEY_P) && debugPiece != game.hand.end()) {
                debugPiece->mod = static_cast<PieceMod>((static_cast<int>(debugPiece->mod) + 1) % (DEBUG_PIECE_MOD_COUNT + 1));
            }
            if (IsKeyPressed(KEY_C) && debugPiece != game.hand.end()) {
                Piece& piece = *debugPiece;
                SquareMod next = static_cast<SquareMod>((static_cast<int>(piece.cells.front().mod) + 1) % (DEBUG_CELL_MOD_COUNT + 1));
                for (Cell& cell : piece.cells) cell.mod = SquareMod::None;
                piece.cells.front().mod = next;
                if (next == SquareMod::Couple) {
                    for (size_t first = 0; first < piece.cells.size(); ++first) {
                        for (size_t second = first + 1; second < piece.cells.size(); ++second) {
                            Cell& a = piece.cells[first];
                            Cell& b = piece.cells[second];
                            if (std::abs(a.x - b.x) + std::abs(a.y - b.y) == 1) {
                                a.mod = b.mod = SquareMod::Couple;
                                first = piece.cells.size();
                                break;
                            }
                        }
                    }
                } else for (Cell& cell : piece.cells) cell.mod = next;
            }
            if (IsKeyPressed(KEY_T)) {
                Vector2 origin = game.board.origin();
                int x = static_cast<int>((mouse.x - origin.x) / BOARD_SQUARE);
                int y = static_cast<int>((mouse.y - origin.y) / BOARD_SQUARE);
                if (x >= 0 && x < game.board.size && y >= 0 && y < game.board.size) {
                    Slot& slot = game.board.grid[y][x];
                    int next = (static_cast<int>(slot.tileEffect) + 1) % (DEBUG_TILE_MOD_COUNT + 1);
                    slot.tileEffect = static_cast<TileEffect>(next);
                    slot.temporaryTileEffect = slot.tileEffect == TileEffect::Block || slot.tileEffect == TileEffect::Debuff ||
                        slot.tileEffect == TileEffect::MassiveDebuff || slot.tileEffect == TileEffect::Cancel || slot.tileEffect == TileEffect::Thorns;
                    if (slot.tileEffect == TileEffect::Claustrophobic && (x == 0 || y == 0 || x == game.board.size - 1 || y == game.board.size - 1))
                        slot.tileEffect = TileEffect::None;
                }
            }
            if (IsKeyPressed(KEY_U) && !combat.enemies.empty()) {
                debugMove = (debugMove + 1) % DEBUG_MOVE_COUNT;
                Enemy& enemy = combat.enemies[debugTarget];
                EnemyMove move;
                move.type = static_cast<EnemyMoveType>(debugMove);
                move.amount = move.type == EnemyMoveType::Heal ? DEBUG_HEAL_PERCENT : DEBUG_BLOCK_AMOUNT;
                move.all = true;
                move.allyName = "Ally";
                move.allyHp = DEBUG_SUMMON_HP;
                move.allyDamage = DEBUG_SUMMON_DAMAGE;
                if (move.type != EnemyMoveType::MaybeNextTime || enemy.boss) {
                    enemy.moves = {move};
                    enemy.moveIndex = 0;
                }
            }
            if (IsKeyPressed(KEY_Y) && !combat.enemies.empty()) {
                Enemy& enemy = combat.enemies[debugTarget];
                if (!enemy.moves.empty() && (enemy.moves[0].type == EnemyMoveType::Heal || enemy.moves[0].type == EnemyMoveType::Block))
                    enemy.moves[0].all = !enemy.moves[0].all;
            }
            if (IsKeyPressed(KEY_O) && !game.drawPile.empty()) game.drawPile.back().mod = PieceMod::NoTax;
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
        ScoreResult score = calculateScore(game.board, nullptr, game.effectsEnabled);
        DrawText(TextFormat("%d x %d = %d", score.chips, score.multiplier, score.score), 55, 270, 28, WHITE);
        DrawText("R rotate  F flip  Enter end turn  L lab", 55, 370, 20, GRAY);
        DrawText("J target  3 Vuln  4 Weak  5 Block  6 Rage", 55, 430, 18, GRAY);
        DrawText("7 Sleep  8 Charm  9 Sponge  0 Cleanse", 55, 455, 18, GRAY);
        DrawText("P piece effect  C cell effect  T tile effect", 55, 490, 17, GRAY);
        DrawText("U set target move  (cycles special moves)", 55, 515, 17, GRAY);
        DrawText("Y toggle Heal/Block target  O No Tax next draw", 55, 540, 17, GRAY);
        if (!game.effectsEnabled) DrawText("Effects disabled next turn", 55, 565, 18, ORANGE);
        DrawText("B board size", 55, 400, 20, GRAY);
        drawButton(END_TURN_BUTTON, "End turn", DARKGREEN);
        DrawText(bossFight ? "Boss" : "Fight", 480, 25, 28, GRAY);
        for (size_t i = 0; i < combat.enemies.size(); ++i) {
            Rectangle box{ ENEMY_START_X + static_cast<float>(i) * (ENEMY_BOX_W + ENEMY_GAP), ENEMY_START_Y, ENEMY_BOX_W, ENEMY_BOX_H };
            DrawRectangleRec(box, combat.enemies[i].hp > 0 ? DARKBLUE : DARKGRAY);
            DrawRectangleLinesEx(box, 3, combat.enemies[i].hp > 0 ? WHITE : GRAY);
            DrawText(TextFormat("Enemy %d: %s", static_cast<int>(i + 1), combat.enemies[i].intentionLabel()), static_cast<int>(box.x + 25), static_cast<int>(box.y + 25), 26, WHITE);
            DrawText(TextFormat("HP: %d", combat.enemies[i].hp), static_cast<int>(box.x + 25), static_cast<int>(box.y + 85), 28, WHITE);
            DrawText(TextFormat("Damage: %d", combat.enemies[i].damage), static_cast<int>(box.x + 25), static_cast<int>(box.y + 135), 25, WHITE);
            const Enemy& enemy = combat.enemies[i];
            std::string statusText;
            for (const Status& status : enemy.statuses) {
                if (!statusText.empty()) statusText += "  ";
                statusText += status.label();
                if (!status.isOnOff()) statusText += ":" + std::to_string(status.amount);
            }
            if (!statusText.empty()) DrawText(statusText.c_str(), static_cast<int>(box.x + 15), static_cast<int>(box.y + 170), 17, YELLOW);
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
        drawEffectTooltip();
    }
};
