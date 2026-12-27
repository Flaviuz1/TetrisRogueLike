#pragma once
// The play grid. It only knows which piece id sits in each square.
#include "piece.cpp"
#include <array>

// The game is always laid out on this canvas; main.cpp scales it to the window.
const int SCREEN_W = 1920;
const int SCREEN_H = 1080;

const int MAX_BOARD = 7;
const float BOARD_SQUARE = 60;

struct Slot {
    int pieceId = 0;                   // 0 = empty
    SquareMod mod = SquareMod::None;
};

struct Board {
    int size = 4;                      // grows up to MAX_BOARD
    std::array<std::array<Slot, MAX_BOARD>, MAX_BOARD> grid{};

    Vector2 origin() const {           // top-left corner, board centred on screen
        float half = size * BOARD_SQUARE / 2;
        return { SCREEN_W / 2.0f - half, SCREEN_H / 2.0f - half };
    }
    bool canPlace(const Piece& piece, GridPos at) const {
        for (const auto& c : piece.cells) {
            int x = at.x + c.x, y = at.y + c.y;
            if (x < 0 || x >= size || y < 0 || y >= size) return false;
            if (grid[y][x].pieceId != 0) return false;
        }
        return true;
    }
    void place(const Piece& piece, GridPos at) {     // call canPlace first
        for (const auto& c : piece.cells)
            grid[at.y + c.y][at.x + c.x] = { piece.id, c.mod };
    }
    void remove(int id) {
        for (auto& row : grid)
            for (auto& slot : row)
                if (slot.pieceId == id) slot = {};
    }
    bool has(int id) const {
        for (const auto& row : grid)
            for (const auto& slot : row)
                if (slot.pieceId == id) return true;
        return false;
    }
    void clear() { grid = {}; }
    void draw() const {
        Vector2 o = origin();
        for (int y = 0; y < size; y++)
            for (int x = 0; x < size; x++) {
                Rectangle r{ o.x + x * BOARD_SQUARE, o.y + y * BOARD_SQUARE, BOARD_SQUARE, BOARD_SQUARE };
                DrawRectangleRec(r, Fade(LIGHTGRAY, 0.2f));
                DrawRectangleLinesEx(r, 3, BLACK);
            }
    }
};