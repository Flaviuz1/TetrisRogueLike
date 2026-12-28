#pragma once
#include "game.cpp"
#include "scene.cpp"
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
    bool event = false;
    bool choosingTiles = false;
    bool rewardsApplied = false;
    std::vector<TileEffect> pendingTiles;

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
            pendingTiles.push_back((TileEffect)effect.value);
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
        if (choosingTiles) {
            if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || pendingTiles.empty()) return;
            Vector2 origin = game.board.origin();
            Vector2 mouse = GetMousePosition();
            int x = static_cast<int>((mouse.x - origin.x) / BOARD_SQUARE);
            int y = static_cast<int>((mouse.y - origin.y) / BOARD_SQUARE);
            if (x < 0 || x >= game.board.size || y < 0 || y >= game.board.size) return;
            TileEffect effect = pendingTiles.front();
            if (!game.board.setTileEffect({x, y}, effect)) return;
            game.tileUpgrades.push_back({effect, {x, y}});
            pendingTiles.erase(pendingTiles.begin());
            if (pendingTiles.empty()) scenes.pop();
            return;
        }
        int required = event ? 1 : 2;
        for (int i = 0; i < (int)options.size(); ++i) {
            Rectangle row{520, 190.0f + i * 92.0f, 760, 72};
            if (clicked(row)) {
                if (selected[i]) { selected[i] = false; --picked; }
                else if (picked < required) { selected[i] = true; ++picked; }
            }
        }
        if (picked == required && (IsKeyPressed(KEY_ENTER) || clicked({820, 810, 220, 60}))) {
            if (!rewardsApplied) {
                for (int i = 0; i < (int)options.size(); ++i) if (selected[i]) grant(options[i]);
                rewardsApplied = true;
            }
            if (!pendingTiles.empty()) { choosingTiles = true; return; }
            scenes.pop();
        }
    }
    void draw() const override {
        if (choosingTiles) {
            DrawText("Choose a tile for the permanent upgrade", 500, 60, 34, WHITE);
            DrawText(TextFormat("Next: %s", tileEffectLabel(pendingTiles.front())), 500, 105, 26, YELLOW);
            game.board.draw();
            return;
        }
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


