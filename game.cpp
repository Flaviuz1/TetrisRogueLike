#pragma once
// Everything that survives between scenes (the current run).
#include "board.cpp"
#include "decks.h"
#include "map.cpp"
#include <algorithm>
#include <random>

struct Game {
    static constexpr int DRAW_PER_TURN = 4;
    std::vector<Piece> drawPile;
    std::vector<Piece> hand;
    std::vector<Piece> discard;
    std::vector<Piece> addons;
    std::vector<TileEffect> tileUpgrades;
    Board board;
    RunMap map;
    int hp = 1000;
    int money = 0;
    bool effectsEnabled = true;
    int nextId = 1;                    // 0 means "empty" on the board
    unsigned int seed = std::random_device{}();
    std::mt19937 rng{seed};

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
        board = Board{};
        hp = 1000;
        money = 0;
        effectsEnabled = true;
        nextId = 1;
        for (const auto& s : startingDeck) drawPile.push_back(make(s));
        std::shuffle(drawPile.begin(), drawPile.end(), rng);
        for (const auto& s : STARTING_ADDONS) addons.push_back(make(s));
        map.generate(rng);
        drawTurn();
    }
    void startFight() {
        drawPile.insert(drawPile.end(), std::make_move_iterator(hand.begin()), std::make_move_iterator(hand.end()));
        drawPile.insert(drawPile.end(), std::make_move_iterator(discard.begin()), std::make_move_iterator(discard.end()));
        hand.clear();
        discard.clear();
        board.clear();
        for (TileEffect effect : tileUpgrades) {
            std::vector<GridPos> open;
            for (int y = 0; y < board.size; ++y) for (int x = 0; x < board.size; ++x)
                if ((effect != TileEffect::Claustrophobic || (x > 0 && y > 0 && x < board.size - 1 && y < board.size - 1)))
                    open.push_back({x, y});
            if (!open.empty()) {
                std::uniform_int_distribution<int> pick(0, static_cast<int>(open.size()) - 1);
                board.setTileEffect(open[pick(rng)], effect);
            }
        }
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
    void drawTurn() {
        size_t drawTarget = hand.size() + DRAW_PER_TURN;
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
    void endTurn(bool holdUnplaced = false) {
        std::vector<Piece> kept;
        for (auto& p : hand) {
            p.cannotPlaceThisTurn = false;
            if (holdUnplaced && !board.has(p.id)) kept.push_back(std::move(p));
            else discard.push_back(std::move(p));
        }
        hand = std::move(kept);
        board.clearPieces();
        drawTurn();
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
