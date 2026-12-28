#pragma once
#include "game.cpp"
#include "scene.cpp"

constexpr int REWARD_OPTION_COUNT = 3;
constexpr int REWARD_FIRST_X = 470;
constexpr int REWARD_FIRST_Y = 250;
constexpr int REWARD_CARD_W = 420;
constexpr int REWARD_CARD_H = 150;
constexpr int REWARD_CARD_GAP = 35;
constexpr int REWARD_TARGET_COLUMNS = 4;
constexpr int REWARD_TARGET_CARD_W = 330;
constexpr int REWARD_TARGET_CARD_H = 105;
constexpr int REWARD_TARGET_X = 420;
constexpr int REWARD_TARGET_Y = 165;
constexpr int REWARD_TARGET_GAP_X = 20;
constexpr int REWARD_TARGET_GAP_Y = 20;
constexpr int REWARD_SCROLL_STEP = 80;

class FightRewardScene : public Scene {
    enum class State { ChooseReward, ChoosePiece, ChooseCell, ChooseTile };
    Game& game;
    std::vector<std::string> options;
    std::string pendingItem;
    bool event = false;
    State state = State::ChooseReward;
    int targetPieceId = 0;
    float scroll = 0;

    std::vector<int> targetPieceIds() const {
        std::vector<int> ids;
        auto accept = [&](const Piece& piece) {
            if (pendingItem.empty()) return;
            const ItemDefinition& item = game.itemData.get(pendingItem);
            if (item.kind == "piece_effect" && piece.mod != PieceMod::None) return;
            if (item.kind == "cell_effect") {
                bool hasEmpty = false;
                for (const Cell& cell : piece.cells) if (cell.mod == SquareMod::None) hasEmpty = true;
                if (!hasEmpty) return;
                if (item.effect == "Couple") {
                    bool hasPair = false;
                    for (const Cell& a : piece.cells) for (const Cell& b : piece.cells)
                        if (a.mod == SquareMod::None && b.mod == SquareMod::None &&
                            std::abs(a.x-b.x) + std::abs(a.y-b.y) == 1) hasPair = true;
                    if (!hasPair) return;
                }
            }
            ids.push_back(piece.id);
        };
        for (const Piece& piece : game.drawPile) accept(piece);
        for (const Piece& piece : game.hand) accept(piece);
        for (const Piece& piece : game.discard) accept(piece);
        return ids;
    }
    void finish(Scenes& scenes) {
        scenes.pop();
    }
    void chooseOption(const std::string& id) {
        const ItemDefinition& item = game.itemData.get(id);
        pendingItem = id;
        if (item.kind == "piece" || item.kind == "addon" || item.kind == "relic") {
            game.grantItem(item);
            pendingItem.clear();
            return;
        }
        if (item.kind == "tile_effect") state = State::ChooseTile;
        else state = State::ChoosePiece;
    }
    bool applyCellEffect(Piece& piece, Cell& selected, SquareMod effect) {
        if (selected.mod != SquareMod::None) return false;
        selected.mod = effect;
        if (effect == SquareMod::Couple) {
            for (Cell& adjacent : piece.cells) {
                if (&adjacent != &selected && adjacent.mod == SquareMod::None &&
                    std::abs(adjacent.x - selected.x) + std::abs(adjacent.y - selected.y) == 1) {
                    adjacent.mod = SquareMod::Couple;
                    return true;
                }
            }
            selected.mod = SquareMod::None;
            return false;
        }
        return true;
    }
    bool selectTargetPiece(Vector2 mouse) {
        std::vector<int> ids = targetPieceIds();
        for (size_t index = 0; index < ids.size(); ++index) {
            int column = static_cast<int>(index % REWARD_TARGET_COLUMNS);
            int row = static_cast<int>(index / REWARD_TARGET_COLUMNS);
            Rectangle card{static_cast<float>(REWARD_TARGET_X + column * (REWARD_TARGET_CARD_W + REWARD_TARGET_GAP_X)),
                           static_cast<float>(REWARD_TARGET_Y + row * (REWARD_TARGET_CARD_H + REWARD_TARGET_GAP_Y) - scroll),
                           static_cast<float>(REWARD_TARGET_CARD_W), static_cast<float>(REWARD_TARGET_CARD_H)};
            if (!CheckCollisionPointRec(mouse, card)) continue;
            targetPieceId = ids[index];
            const ItemDefinition& item = game.itemData.get(pendingItem);
            Piece* piece = game.find(targetPieceId);
            if (!piece) return false;
            if (item.kind == "piece_effect") {
                piece->mod = pieceEffectFromName(item.effect);
                pendingItem.clear();
                state = State::ChooseReward;
            } else state = State::ChooseCell;
            return true;
        }
        return false;
    }
    bool chooseCell(Vector2 mouse) {
        Piece* piece = game.find(targetPieceId);
        if (!piece) return false;
        const ItemDefinition& item = game.itemData.get(pendingItem);
        float square = 90;
        float left = SCREEN_W / 2.0f - piece->width() * square / 2;
        float top = 260;
        for (Cell& cell : piece->cells) {
            Rectangle box{left + cell.x * square, top + cell.y * square, square, square};
            if (!CheckCollisionPointRec(mouse, box)) continue;
            if (!applyCellEffect(*piece, cell, cellEffectFromName(item.effect))) return false;
            pendingItem.clear();
            state = State::ChooseReward;
            return true;
        }
        return false;
    }
public:
    explicit FightRewardScene(Game& game, bool eventChoice = false) : game(game), event(eventChoice) {
        if (!event) game.money += 25;
        std::vector<std::string> pool;
        for (const auto& [id, item] : game.itemData.items) if (item.kind != "relic") pool.push_back(id);
        std::shuffle(pool.begin(), pool.end(), game.rng);
        size_t count = std::min<size_t>(REWARD_OPTION_COUNT, pool.size());
        options.assign(pool.begin(), pool.begin() + count);
    }
    void update(Scenes& scenes) override {
        Vector2 mouse = GetMousePosition();
        if (state == State::ChooseReward) {
            for (size_t index = 0; index < options.size(); ++index) {
                Rectangle card{static_cast<float>(REWARD_FIRST_X + index * (REWARD_CARD_W + REWARD_CARD_GAP)),
                               static_cast<float>(REWARD_FIRST_Y), static_cast<float>(REWARD_CARD_W), static_cast<float>(REWARD_CARD_H)};
                if (clicked(card)) { chooseOption(options[index]); return; }
            }
            if (clicked({760, 760, 400, 70}) || IsKeyPressed(KEY_ESCAPE)) finish(scenes);
            return;
        }
        if (state == State::ChoosePiece) {
            scroll = std::clamp(scroll - GetMouseWheelMove() * REWARD_SCROLL_STEP, 0.0f, 1600.0f);
            if (IsKeyPressed(KEY_ESCAPE)) { pendingItem.clear(); state = State::ChooseReward; return; }
            selectTargetPiece(mouse);
            return;
        }
        if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return;
        if (state == State::ChooseCell) {
            if (IsKeyPressed(KEY_ESCAPE)) { state = State::ChoosePiece; targetPieceId = 0; return; }
            chooseCell(mouse);
            return;
        }
        if (state == State::ChooseTile && IsKeyPressed(KEY_ESCAPE)) {
            pendingItem.clear();
            state = State::ChooseReward;
            return;
        }
        if (state == State::ChooseTile) {
            Vector2 origin = game.board.origin();
            int x = static_cast<int>((mouse.x - origin.x) / BOARD_SQUARE);
            int y = static_cast<int>((mouse.y - origin.y) / BOARD_SQUARE);
            TileEffect effect = tileEffectFromName(game.itemData.get(pendingItem).effect);
            if (game.board.setTileEffect({x, y}, effect)) {
                game.tileUpgrades.push_back({effect, {x, y}});
                pendingItem.clear();
                state = State::ChooseReward;
            }
        }
    }
    void draw() const override {
        if (state == State::ChooseReward) {
            DrawText(event ? "Event: choose one" : "Fight reward: $25 and choose one", 500, 90, 38, WHITE);
            for (size_t index = 0; index < options.size(); ++index) {
                const ItemDefinition& item = game.itemData.get(options[index]);
                Rectangle card{static_cast<float>(REWARD_FIRST_X + index * (REWARD_CARD_W + REWARD_CARD_GAP)),
                               static_cast<float>(REWARD_FIRST_Y), static_cast<float>(REWARD_CARD_W), static_cast<float>(REWARD_CARD_H)};
                DrawRectangleRec(card, DARKBLUE);
                DrawRectangleLinesEx(card, 3, WHITE);
                DrawText(item.id.c_str(), static_cast<int>(card.x + 18), static_cast<int>(card.y + 22), 25, WHITE);
                DrawText(TextFormat("%s  |  $%d", item.rarity.c_str(), item.price), static_cast<int>(card.x + 18), static_cast<int>(card.y + 75), 20, LIGHTGRAY);
            }
            drawButton({760, 760, 400, 70}, "Skip", DARKGRAY);
        } else if (state == State::ChoosePiece) {
            DrawText("Choose a piece to receive the effect", 470, 55, 34, WHITE);
            DrawText(pendingItem.c_str(), 470, 105, 25, YELLOW);
            std::vector<int> ids = targetPieceIds();
            for (size_t index = 0; index < ids.size(); ++index) {
                int column = static_cast<int>(index % REWARD_TARGET_COLUMNS);
                int row = static_cast<int>(index / REWARD_TARGET_COLUMNS);
                Rectangle card{static_cast<float>(REWARD_TARGET_X + column * (REWARD_TARGET_CARD_W + REWARD_TARGET_GAP_X)),
                               static_cast<float>(REWARD_TARGET_Y + row * (REWARD_TARGET_CARD_H + REWARD_TARGET_GAP_Y) - scroll),
                               static_cast<float>(REWARD_TARGET_CARD_W), static_cast<float>(REWARD_TARGET_CARD_H)};
                if (card.y + card.height < 130 || card.y > SCREEN_H) continue;
                DrawRectangleRec(card, DARKGRAY);
                DrawRectangleLinesEx(card, 2, WHITE);
                DrawText(TextFormat("Piece %d  (%d cells)", ids[index], static_cast<int>(game.find(ids[index])->cells.size())),
                         static_cast<int>(card.x + 14), static_cast<int>(card.y + 35), 21, WHITE);
            }
        } else if (state == State::ChooseCell) {
            DrawText("Click a cell on this piece", 600, 130, 32, WHITE);
            DrawText(pendingItem.c_str(), 600, 180, 24, YELLOW);
            Piece* piece = game.find(targetPieceId);
            if (piece) {
                Piece preview = *piece;
                preview.pos = {SCREEN_W / 2.0f - preview.width() * 45, 260};
                preview.size = 90;
                preview.draw();
            }
        } else {
            DrawText("Choose a tile for the permanent upgrade", 500, 60, 34, WHITE);
            DrawText(pendingItem.c_str(), 500, 105, 26, YELLOW);
            game.board.draw();
        }
    }
};
