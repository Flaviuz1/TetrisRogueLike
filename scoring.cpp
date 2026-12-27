#pragma once
// Pure board scoring. Include from the game's single translation unit.
#include "board.cpp"
#include <queue>
#include <vector>

constexpr int CHIPS_PER_SQUARE = 10;
constexpr int CHIPS_PER_STEP = 5;

struct ScoreResult {
    int chips = 0;
    int multiplier = 1;
    int score = 0;
    std::vector<GridPos> visitOrder;
    std::array<std::array<int, MAX_BOARD>, MAX_BOARD> squareChips{};
};

inline ScoreResult calculateScore(const Board& board) {
    ScoreResult result;
    std::array<std::array<bool, MAX_BOARD>, MAX_BOARD> visited{};
    constexpr int dx[] = {1, -1, 0, 0};
    constexpr int dy[] = {0, 0, 1, -1};

    for (int y = 0; y < board.size; ++y) {
        for (int x = 0; x < board.size; ++x) {
            if (board.grid[y][x].pieceId == 0 || visited[y][x]) continue;

            std::queue<GridPos> pending;
            pending.push({x, y});
            visited[y][x] = true;
            while (!pending.empty()) {
                GridPos at = pending.front();
                pending.pop();
                int distance = result.squareChips[at.y][at.x];
                // Store BFS distance temporarily, then convert it to chips.
                result.visitOrder.push_back(at);
                for (int direction = 0; direction < 4; ++direction) {
                    int nx = at.x + dx[direction];
                    int ny = at.y + dy[direction];
                    if (nx < 0 || nx >= board.size || ny < 0 || ny >= board.size ||
                        visited[ny][nx] || board.grid[ny][nx].pieceId == 0) continue;
                    visited[ny][nx] = true;
                    result.squareChips[ny][nx] = distance + 1;
                    pending.push({nx, ny});
                }
            }
        }
    }

    for (const GridPos& at : result.visitOrder) {
        int& chips = result.squareChips[at.y][at.x];
        chips = CHIPS_PER_SQUARE + CHIPS_PER_STEP * chips;
        result.chips += chips;
    }

    for (int y = 0; y < board.size; ++y) {
        bool full = true;
        for (int x = 0; x < board.size; ++x)
            if (board.grid[y][x].pieceId == 0) full = false;
        if (full) ++result.multiplier;
    }
    for (int x = 0; x < board.size; ++x) {
        bool full = true;
        for (int y = 0; y < board.size; ++y)
            if (board.grid[y][x].pieceId == 0) full = false;
        if (full) ++result.multiplier;
    }
    bool boardFull = true;
    for (int y = 0; y < board.size; ++y)
        for (int x = 0; x < board.size; ++x)
            if (board.grid[y][x].pieceId == 0) boardFull = false;
    if (boardFull && board.size > 0) {
        result.multiplier += 3;
    }
    result.score = result.chips * result.multiplier;
    return result;
}
