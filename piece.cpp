#pragma once
// A piece: its shape, its upgrades, and where it is drawn.
#include "raylib.h"
#include "raymath.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

enum class SquareMod { None };
enum class PieceMod { None };

struct Cell {
    int x, y;                          // offset inside the piece
    SquareMod mod = SquareMod::None;   // upgrade on this square
};

struct GridPos { int x, y; };

struct Piece {
    int id = 0;                        // unique per copy
    std::vector<Cell> cells;
    PieceMod mod = PieceMod::None;     // upgrade on the whole piece

    Vector2 pos{0, 0};                 // where it is drawn now
    Vector2 target{0, 0};              // where it is heading
    Vector2 home{0, 0};                // its place in the hand
    float size = 40;                   // square size now
    float targetSize = 40;             // square size it is growing to

    // ---- shape ----
    void normalize() {                 // shift so the smallest x and y are 0
        int minX = cells[0].x, minY = cells[0].y;
        for (const auto& c : cells) {
            minX = std::min(minX, c.x);
            minY = std::min(minY, c.y);
        }
        for (auto& c : cells) { c.x -= minX; c.y -= minY; }
    }
    void rotate() {
        for (auto& c : cells) {
            int oldX = c.x;
            c.x = -c.y;
            c.y = oldX;
        }
        normalize();
    }
    void flip() {
        for (auto& c : cells) c.x = -c.x;
        normalize();
    }
    int width() const {
        int w = 0;
        for (const auto& c : cells) w = std::max(w, c.x + 1);
        return w;
    }
    int height() const {
        int h = 0;
        for (const auto& c : cells) h = std::max(h, c.y + 1);
        return h;
    }
    Cell anchor() const {              // the square with the most neighbours
        Cell best = cells[0];
        int bestCount = -1;
        for (const auto& a : cells) {
            int count = 0;
            for (const auto& b : cells)
                if (std::abs(a.x - b.x) + std::abs(a.y - b.y) == 1) count++;
            if (count > bestCount) { bestCount = count; best = a; }
        }
        return best;
    }

    // ---- movement ----
    void animate(float speed = 0.25f) {
        pos = Vector2Lerp(pos, target, speed);
        size = Lerp(size, targetSize, speed);
    }
    void moveTo(Vector2 where, float squareSize) {
        target = where;
        targetSize = squareSize;
    }
    void follow(Vector2 mouse, float squareSize) {   // while dragged
        Cell a = anchor();
        moveTo({mouse.x - (a.x + 0.5f) * squareSize, mouse.y - (a.y + 0.5f) * squareSize}, squareSize);
        animate(0.3f);
    }
    // grid position of the piece's (0,0) if it were dropped at the mouse
    GridPos dropCell(Vector2 mouse, Vector2 gridOrigin, float squareSize) const {
        Cell a = anchor();
        return { (int)std::floor((mouse.x - gridOrigin.x) / squareSize) - a.x,
                 (int)std::floor((mouse.y - gridOrigin.y) / squareSize) - a.y };
    }

    // ---- screen ----
    bool contains(Vector2 p) const {
        for (const auto& c : cells)
            if (CheckCollisionPointRec(p, {pos.x + c.x * size, pos.y + c.y * size, size, size}))
                return true;
        return false;
    }
    void draw(float alpha = 1.0f) const {
        const Color colors[] = { RED, ORANGE, GOLD, GREEN, SKYBLUE, PURPLE };
        for (const auto& c : cells) {
            Rectangle r{ pos.x + c.x * size, pos.y + c.y * size, size, size };
            DrawRectangleRec(r, Fade(colors[id % 6], alpha));
            DrawRectangleLinesEx(r, 3, BLACK);
        }
    }
};
