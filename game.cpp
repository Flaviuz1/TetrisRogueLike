#pragma once
// Everything that survives between scenes (the current run).
#include "board.cpp"
#include "decks.h"
#include "map.cpp"
#include "enemy_data.cpp"
#include "item_data.cpp"
#include "event_data.cpp"
#include "relic_data.cpp"
#include <algorithm>
#include <random>

constexpr int MAX_ACTS = 4;
constexpr int REMOVE_PIECE_BASE_PRICE = 75;
constexpr int REMOVE_PIECE_PRICE_STEP = 25;
constexpr int ASCENSION_START_HP_STEP = 100;
constexpr int ASCENSION_START_HP_FIRST_LEVEL = 3;
constexpr int ASCENSION_DRAW_REDUCTION_LEVEL = 4;
constexpr int ASCENSION_DRAW_REDUCTION = 1;

struct Game {
    static constexpr int DRAW_PER_TURN = 4;
    std::vector<Piece> drawPile;
    std::vector<Piece> hand;
    std::vector<Piece> discard;
    std::vector<Piece> addons;
    struct TileUpgrade { TileEffect effect; GridPos at; };
    std::vector<TileUpgrade> tileUpgrades;
    Board board;
    RunMap map;
    EnemyData enemyData;
    ItemData itemData;
    EventData eventData;
    RelicData relicData;
    std::map<int, EnemyFightPools> remainingFights;
    int currentAct = 1;
    int ascension = 0;
    int normalFightsStarted = 0;
    std::vector<std::string> relics;
    std::vector<std::string> ownedEffects;
    int piecesRemoved = 0;
    int hp = 1000;
    int money = 0;
    bool effectsEnabled = true;
    bool secondWindUsed = false;
    bool emergencyKitUsed = false;
    int nextId = 1;                    // 0 means "empty" on the board
    unsigned int seed = std::random_device{}();
    std::mt19937 rng{seed};

    Game() {
        enemyData.load("data/enemies.json");
        itemData.load("data/items.json");
        eventData.load("data/events.json");
        relicData.load("data/relics.json");
        for (const auto& [id, item] : itemData.items) if (item.kind == "relic") {
            const RelicDefinition& relic = relicData.get(id);
            if (item.price != relic.price) throw std::runtime_error("Relic price mismatch for " + id);
        }
        for (const auto& [id, relic] : relicData.relics) {
            (void)relic;
            if (!itemData.items.contains(id) || itemData.get(id).kind != "relic")
                throw std::runtime_error("Relic is missing its item definition: " + id);
        }
        for (const EventDefinition& event : eventData.events) {
            if (!event.requiresRelic.empty() && itemData.get(event.requiresRelic).kind != "relic")
                throw std::runtime_error("Event requires a non-relic item: " + event.requiresRelic);
            for (const EventChoice& choice : event.choices)
                if (!choice.itemId.empty()) (void)itemData.get(choice.itemId);
        }
    }

    Piece make(const Shape& shape) {
        Piece p;
        p.id = nextId++;
        p.cells = shape;
        return p;
    }
    void newRun(const std::vector<Shape>& startingDeck) {
        drawPile.clear();
        hand.clear();
        discard.clear();
        addons.clear();
        tileUpgrades.clear();
        relics.clear();
        ownedEffects.clear();
        secondWindUsed = false;
        emergencyKitUsed = false;
        piecesRemoved = 0;
        remainingFights = enemyData.fights;
        for (auto& [act, pools] : remainingFights) {
            (void)act;
            std::shuffle(pools.easy.begin(), pools.easy.end(), rng);
            std::shuffle(pools.hard.begin(), pools.hard.end(), rng);
            std::shuffle(pools.elite.begin(), pools.elite.end(), rng);
            std::shuffle(pools.boss.begin(), pools.boss.end(), rng);
        }
        currentAct = 1;
        normalFightsStarted = 0;
        board = Board{};
        hp = std::max(400, HEAL_BASE_HP - std::max(0, ascension - ASCENSION_START_HP_FIRST_LEVEL + 1) * ASCENSION_START_HP_STEP);
        money = 0;
        effectsEnabled = true;
        nextId = 1;
        for (const auto& s : startingDeck) drawPile.push_back(make(s));
        std::shuffle(drawPile.begin(), drawPile.end(), rng);
        for (const auto& s : STARTING_ADDONS) addons.push_back(make(s));
        map.generate(rng);
        drawTurn();
    }
    void advanceAct() {
        if (currentAct >= MAX_ACTS) return;
        ++currentAct;
        board.size = currentAct + 3;
        board.clear();
        map.generate(rng);
    }
    std::vector<std::string> chooseFight(bool boss = false, bool elite = false) {
        auto original = enemyData.fights.find(currentAct);
        auto remaining = remainingFights.find(currentAct);
        if (original == enemyData.fights.end() || remaining == remainingFights.end())
            throw std::runtime_error("Missing enemy fight pool for act " + std::to_string(currentAct));
        auto& source = boss ? original->second.boss : elite ? original->second.elite :
            normalFightsStarted < (ascension >= 7 ? 1 : 3) ? original->second.easy : original->second.hard;
        auto& pool = boss ? remaining->second.boss : elite ? remaining->second.elite :
            normalFightsStarted < (ascension >= 7 ? 1 : 3) ? remaining->second.easy : remaining->second.hard;
        if (pool.empty()) { pool = source; std::shuffle(pool.begin(), pool.end(), rng); }
        if (pool.empty()) throw std::runtime_error("Enemy fight pool is empty for act " + std::to_string(currentAct));
        auto fight = std::move(pool.back());
        pool.pop_back();
        if (!boss && !elite) ++normalFightsStarted;
        return fight;
    }
    void grantItem(const ItemDefinition& item) {
        if (item.kind == "piece") drawPile.push_back(make(item.shape));
        else if (item.kind == "addon") addons.push_back(make(item.shape));
        else if (item.kind == "relic") addRelic(item.id);
        else ownedEffects.push_back(item.id);
    }
    bool hasRelic(const std::string& id) const {
        return std::find(relics.begin(), relics.end(), id) != relics.end();
    }
    void addRelic(const std::string& id) {
        (void)relicData.get(id);
        if (!hasRelic(id)) relics.push_back(id);
    }
    std::string randomRelicId() {
        std::vector<std::string> available;
        for (const auto& [id, definition] : relicData.relics) {
            (void)definition;
            if (!hasRelic(id)) available.push_back(id);
        }
        if (available.empty()) return {};
        std::uniform_int_distribution<int> pick(0, static_cast<int>(available.size()) - 1);
        return available[pick(rng)];
    }
    int relicValue(const std::string& id) const {
        return hasRelic(id) ? relicData.get(id).value : 0;
    }
    void damagePlayer(int amount) {
        if (amount <= 0) return;
        int hpBefore = hp;
        if (hp - amount <= 0 && hasRelic("second_wind") && !secondWindUsed) {
            hp = 1;
            secondWindUsed = true;
        } else hp -= amount;
        if (hp < hpBefore && hasRelic("emergency_kit") && !emergencyKitUsed) {
            hp = std::min(HEAL_BASE_HP, hp + relicValue("emergency_kit"));
            emergencyKitUsed = true;
        }
    }
    int removePiecePrice() const { return REMOVE_PIECE_BASE_PRICE + piecesRemoved * REMOVE_PIECE_PRICE_STEP; }
    int deckSize() const { return static_cast<int>(drawPile.size() + hand.size() + discard.size()); }
    bool removePiece(int id) {
        auto eraseId = [id](std::vector<Piece>& pieces) {
            auto found = std::find_if(pieces.begin(), pieces.end(), [id](const Piece& piece) { return piece.id == id; });
            if (found == pieces.end()) return false;
            pieces.erase(found);
            return true;
        };
        bool removed = eraseId(drawPile) || eraseId(hand) || eraseId(discard);
        if (removed) board.remove(id);
        return removed;
    }
    void startFight() {
        drawPile.insert(drawPile.end(), std::make_move_iterator(hand.begin()), std::make_move_iterator(hand.end()));
        drawPile.insert(drawPile.end(), std::make_move_iterator(discard.begin()), std::make_move_iterator(discard.end()));
        hand.clear();
        discard.clear();
        board.clear();
        emergencyKitUsed = false;
        for (const TileUpgrade& upgrade : tileUpgrades)
            board.setTileEffect(upgrade.at, upgrade.effect);
        effectsEnabled = true;
        std::shuffle(drawPile.begin(), drawPile.end(), rng);
        drawTurn();
    }
    void replaceDeckForTesting(const std::vector<Shape>& deck) {
        drawPile.clear();
        hand.clear();
        discard.clear();
        board.clear();
        nextId = 1;
        for (const auto& shape : deck) drawPile.push_back(make(shape));
        std::shuffle(drawPile.begin(), drawPile.end(), rng);
        drawTurn();
    }
    void drawTurn(int drawLess = 0) {
        int baseDraw = hasRelic("spare_hand") ? relicValue("spare_hand") : DRAW_PER_TURN;
        int ascensionDrawLess = ascension >= ASCENSION_DRAW_REDUCTION_LEVEL ? ASCENSION_DRAW_REDUCTION : 0;
        size_t drawCount = static_cast<size_t>(std::max(0, baseDraw - drawLess - ascensionDrawLess));
        size_t drawTarget = hand.size() + drawCount;
        while (hand.size() < drawTarget) {
            if (drawPile.empty()) {
                if (discard.empty()) break;
                drawPile = std::move(discard);
                discard.clear();
                std::shuffle(drawPile.begin(), drawPile.end(), rng);
            }
            bool noTax = effectsEnabled && drawPile.back().mod == PieceMod::NoTax;
            hand.push_back(std::move(drawPile.back()));
            drawPile.pop_back();
            if (noTax) ++drawTarget;
        }
    }
    void endTurn(bool holdUnplaced = false, int drawLess = 0) {
        std::vector<Piece> kept;
        for (auto& p : hand) {
            p.cannotPlaceThisTurn = false;
            p.relicBonusChips = 0;
            if (holdUnplaced && !board.has(p.id)) kept.push_back(std::move(p));
            else discard.push_back(std::move(p));
        }
        hand = std::move(kept);
        board.clearPieces();
        drawTurn(drawLess);
    }
    // don't keep this pointer around: adding to the deck can move pieces
    Piece* find(int id) {
        for (auto& p : hand)
            if (p.id == id) return &p;
        for (auto& p : drawPile)
            if (p.id == id) return &p;
        for (auto& p : discard)
            if (p.id == id) return &p;
        return nullptr;
    }
};
