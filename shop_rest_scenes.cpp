#pragma once
#include "game.cpp"
#include "scene.cpp"
#include "piece_removal_scene.cpp"

constexpr int SHOP_REROLL_PRICE = 10;
constexpr int SHOP_CARD_COLUMNS = 6;
constexpr int SHOP_CARD_X = 45;
constexpr int SHOP_CARD_Y = 180;
constexpr int SHOP_CARD_W = 280;
constexpr int SHOP_CARD_H = 145;
constexpr int SHOP_CARD_GAP_X = 14;
constexpr int SHOP_ROW_GAP = 32;

struct ShopOffer { std::string id; int row = 0; int column = 0; };
class ShopScene : public Scene {
    Game& game;
    std::vector<ShopOffer> offers;
    bool rerollUsed = false;

    void sampleGroup(const std::vector<std::string>& source, int count, int row, int firstColumn) {
        std::vector<std::string> affordable;
        for (const std::string& id : source) {
            const ItemDefinition& item = game.itemData.get(id);
            if (item.price <= game.money && (item.kind != "relic" ||
                std::find(game.relics.begin(), game.relics.end(), item.id) == game.relics.end())) affordable.push_back(id);
        }
        std::shuffle(affordable.begin(), affordable.end(), game.rng);
        for (int i = 0; i < count && i < static_cast<int>(affordable.size()); ++i)
            offers.push_back({affordable[i], row, firstColumn + i});
    }
    void generateOffers() {
        offers.clear();
        sampleGroup(game.itemData.idsOfKind("piece"), 3, 0, 0);
        std::vector<std::string> effects;
        for (const char* kind : {"cell_effect", "piece_effect", "tile_effect"}) {
            auto ids = game.itemData.idsOfKind(kind);
            effects.insert(effects.end(), ids.begin(), ids.end());
        }
        sampleGroup(effects, 3, 0, 3);
        sampleGroup(game.itemData.idsOfKind("addon"), 2, 1, 0);
        sampleGroup(game.itemData.idsOfKind("relic"), 2, 1, 3);
    }
    Rectangle cardRect(const ShopOffer& offer) const {
        return {static_cast<float>(SHOP_CARD_X + offer.column * (SHOP_CARD_W + SHOP_CARD_GAP_X)),
                static_cast<float>(SHOP_CARD_Y + offer.row * (SHOP_CARD_H + SHOP_ROW_GAP)),
                static_cast<float>(SHOP_CARD_W), static_cast<float>(SHOP_CARD_H)};
    }
    void purgeUnaffordable() {
        std::erase_if(offers, [&](const ShopOffer& offer) { return game.itemData.get(offer.id).price > game.money; });
    }
public:
    explicit ShopScene(Game& game) : game(game) { generateOffers(); }
    void update(Scenes& scenes) override {
        for (size_t i = 0; i < offers.size(); ++i) {
            if (!clicked(cardRect(offers[i]))) continue;
            const ItemDefinition& item = game.itemData.get(offers[i].id);
            if (game.money < item.price) return;
            game.money -= item.price;
            game.grantItem(item);
            offers.erase(offers.begin() + static_cast<std::ptrdiff_t>(i));
            purgeUnaffordable();
            return;
        }
        Rectangle rerollButton{600, 650, 260, 70};
        if (!rerollUsed && game.money >= SHOP_REROLL_PRICE && clicked(rerollButton)) {
            game.money -= SHOP_REROLL_PRICE;
            rerollUsed = true;
            generateOffers();
            return;
        }
        int removePrice = game.removePiecePrice();
        Rectangle removeButton{900, 650, 340, 70};
        if (game.deckSize() > 1 && game.money >= removePrice && clicked(removeButton)) {
            scenes.push(std::make_unique<PieceRemovalScene>(game, removePrice, true));
            return;
        }
        if (IsKeyPressed(KEY_ESCAPE) || clicked({1450, 650, 260, 70})) scenes.pop();
    }
    void draw() const override {
        DrawText("SHOP", 70, 45, 44, WHITE);
        DrawText(TextFormat("Money: $%d", game.money), 70, 105, 28, GOLD);
        for (const ShopOffer& offer : offers) {
            const ItemDefinition& item = game.itemData.get(offer.id);
            Rectangle card = cardRect(offer);
            DrawRectangleRec(card, DARKBLUE);
            DrawRectangleLinesEx(card, 2, WHITE);
            DrawText(item.id.c_str(), static_cast<int>(card.x + 12), static_cast<int>(card.y + 22), 19, WHITE);
            DrawText(item.rarity.c_str(), static_cast<int>(card.x + 12), static_cast<int>(card.y + 65), 17, GRAY);
            DrawText(TextFormat("$%d", item.price), static_cast<int>(card.x + 12), static_cast<int>(card.y + 105), 22, GOLD);
        }
        drawButton({600, 650, 260, 70}, TextFormat("Reroll ($%d)", SHOP_REROLL_PRICE), !rerollUsed && game.money >= SHOP_REROLL_PRICE ? PURPLE : DARKGRAY);
        int removePrice = game.removePiecePrice();
        drawButton({900, 650, 340, 70}, TextFormat("Remove piece ($%d)", removePrice), game.deckSize() > 1 && game.money >= removePrice ? MAROON : DARKGRAY);
        drawButton({1450, 650, 260, 70}, "Leave", DARKGREEN);
    }
};

constexpr int REST_HEAL_PERCENT = 30;
class RestScene : public Scene {
    Game& game;
    bool choosingTile = false;
    bool removalPending = false;
public:
    explicit RestScene(Game& game) : game(game) {}
    void update(Scenes& scenes) override {
        if (removalPending) { scenes.pop(); return; }
        if (choosingTile) {
            if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return;
            Vector2 origin = game.board.origin();
            Vector2 mouse = GetMousePosition();
            int x = static_cast<int>((mouse.x-origin.x)/BOARD_SQUARE);
            int y = static_cast<int>((mouse.y-origin.y)/BOARD_SQUARE);
            if (game.board.setTileEffect({x,y}, TileEffect::Buff)) {
                game.tileUpgrades.push_back({TileEffect::Buff, {x,y}});
                scenes.pop();
            }
            return;
        }
        if (clicked({480, 420, 280, 90})) {
            game.hp = std::min(HEAL_BASE_HP, game.hp + HEAL_BASE_HP * REST_HEAL_PERCENT / 100);
            scenes.pop();
        } else if (clicked({820, 420, 320, 90})) choosingTile = true;
        else if (clicked({1200, 420, 300, 90}) && game.deckSize() > 1) {
            removalPending = true;
            scenes.push(std::make_unique<PieceRemovalScene>(game, 0));
        } else if (IsKeyPressed(KEY_ESCAPE)) scenes.pop();
    }
    void draw() const override {
        if (choosingTile) {
            DrawText("Choose a tile for the rare permanent Buff", 500, 60, 34, WHITE);
            game.board.draw();
            return;
        }
        DrawText("REST", 70, 45, 44, WHITE);
        DrawText(TextFormat("HP: %d / %d", game.hp, HEAL_BASE_HP), 70, 110, 30, WHITE);
        drawButton({480, 420, 280, 90}, "Heal 30%", DARKGREEN);
        drawButton({820, 420, 320, 90}, "Rare tile Buff", PURPLE);
        drawButton({1200, 420, 300, 90}, "Remove a piece", game.deckSize() > 1 ? MAROON : DARKGRAY);
    }
};
