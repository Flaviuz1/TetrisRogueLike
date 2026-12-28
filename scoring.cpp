#pragma once
// Pure board scoring. Include from the game's single translation unit.
#include "board.cpp"
#include <queue>
#include <random>
#include <unordered_map>
#include <unordered_set>

constexpr int CHIPS_PER_SQUARE = 2;
constexpr int CHIPS_PER_STEP = 1;
constexpr int STRONG_CHIP_MULTIPLIER = 2;
constexpr int TEAM_PLAYER_CHIP_MULTIPLIER = 2;
constexpr int MAGIC_FAMILY_NUMBER_MULTIPLIER = 2;
constexpr float LAZY_GENIUS_NUMBER_MULTIPLIER = 1.5f;
constexpr int UNITED_PERCENT = 25;
constexpr int WORDLE_NOTHING_PERCENT = 70;
constexpr int WORDLE_CHIPS_PERCENT = 25;
constexpr int WORDLE_EXTRA_CHIPS = 3;
constexpr int WORDLE_EXTRA_MULT = 1;
constexpr int TILE_BUFF_MULTIPLIER = 2;
constexpr int TILE_DEBUFF_PERCENT = 50;
constexpr int TILE_CLAUSTRO_FILLED_MULT = 2;
constexpr int TILE_CLAUSTRO_EMPTY_MULT = 5;
constexpr int TILE_EXCEL_SINGLE_MULT = 1;
constexpr int TILE_EXCEL_DOUBLE_MULT = 3;
constexpr int TILE_BIG_BOY_GROUP_SIZE = 4;
constexpr int TILE_BIG_BOY_MULT_PER_GROUP = 1;
constexpr int COUPLE_MULTIPLIER_FORMULA_OFFSET = 1;
constexpr int TILE_THORNS_DAMAGE = 20;
constexpr int SCORE_PERCENT_BASE = 100;
constexpr int SCORE_ROUNDING_BIAS = 50;
constexpr int WORDLE_CELLS = 5;
constexpr int WORDLE_ROLL_MAX = 99;

inline int roundPositive(float value) { return static_cast<int>(std::floor(value + 0.5f)); }

struct ScoreResult {
    int chips = 0;
    int multiplier = 1;
    int score = 0;
    bool holdUnplaced = false;
    int thornsDamage = 0;
    std::vector<GridPos> visitOrder;
    std::array<std::array<int, MAX_BOARD>, MAX_BOARD> squareChips{};
};

inline bool pieceIsMagicFamily(const Board& board, int id) {
    int cells = 0;
    int effected = 0;
    PieceMod mod = PieceMod::None;
    for (int y = 0; y < board.size; ++y) for (int x = 0; x < board.size; ++x) {
        const Slot& slot = board.grid[y][x];
        if (slot.pieceId != id) continue;
        ++cells;
        if (slot.mod != SquareMod::None) ++effected;
        mod = slot.pieceMod;
    }
    return cells > 0 && cells == effected && mod == PieceMod::MagicFamily;
}

inline bool isStraightHorizontalFive(const Board& board, int id) {
    int count = 0, minX = MAX_BOARD, maxX = -1, row = -1;
    for (int y = 0; y < board.size; ++y) for (int x = 0; x < board.size; ++x) {
        if (board.grid[y][x].pieceId != id) continue;
        if (row < 0) row = y;
        if (row != y) return false;
        minX = std::min(minX, x);
        maxX = std::max(maxX, x);
        ++count;
    }
    return count == 5 && maxX - minX + 1 == 5;
}

inline ScoreResult calculateScore(const Board& board, std::mt19937* rng = nullptr, bool effectsEnabled = true) {
    ScoreResult result;
    std::array<std::array<bool, MAX_BOARD>, MAX_BOARD> visited{};
    constexpr int dx[] = {1, -1, 0, 0};
    constexpr int dy[] = {0, 0, 1, -1};

    for (int y = 0; y < board.size; ++y) for (int x = 0; x < board.size; ++x) {
        if (board.grid[y][x].pieceId == 0 || visited[y][x]) continue;
        std::queue<GridPos> pending;
        pending.push({x, y});
        visited[y][x] = true;
        while (!pending.empty()) {
            GridPos at = pending.front(); pending.pop();
            int distance = result.squareChips[at.y][at.x];
            result.visitOrder.push_back(at);
            for (int direction = 0; direction < 4; ++direction) {
                int nx = at.x + dx[direction], ny = at.y + dy[direction];
                if (nx < 0 || nx >= board.size || ny < 0 || ny >= board.size || visited[ny][nx] || board.grid[ny][nx].pieceId == 0) continue;
                visited[ny][nx] = true;
                result.squareChips[ny][nx] = distance + 1;
                pending.push({nx, ny});
            }
        }
    }

    std::unordered_map<int, int> pieceCellCount;
    std::unordered_map<int, bool> pieceTileBuff;
    for (const GridPos& at : result.visitOrder) {
        const Slot& slot = board.grid[at.y][at.x];
        ++pieceCellCount[slot.pieceId];
        if (slot.tileEffect == TileEffect::Buff) pieceTileBuff[slot.pieceId] = true;
        if (effectsEnabled && slot.tileEffect == TileEffect::HoldEm) result.holdUnplaced = true;
        if (effectsEnabled && slot.tileEffect == TileEffect::Thorns) result.thornsDamage += TILE_THORNS_DAMAGE;
    }

    std::unordered_map<int, bool> pieceMassiveDebuff;
    std::unordered_map<int, bool> pieceDebuff;
    for (const GridPos& at : result.visitOrder) {
        const Slot& slot = board.grid[at.y][at.x];
        if (slot.tileEffect == TileEffect::MassiveDebuff) pieceMassiveDebuff[slot.pieceId] = true;
        if (slot.tileEffect == TileEffect::Debuff) pieceDebuff[slot.pieceId] = true;
    }

    for (const GridPos& at : result.visitOrder) {
        const Slot& slot = board.grid[at.y][at.x];
        int chips = CHIPS_PER_SQUARE + CHIPS_PER_STEP * result.squareChips[at.y][at.x];
        if (effectsEnabled && slot.mod == SquareMod::Strong) {
            int multiplier = STRONG_CHIP_MULTIPLIER;
            if (pieceIsMagicFamily(board, slot.pieceId)) multiplier *= MAGIC_FAMILY_NUMBER_MULTIPLIER;
            if (slot.pieceMod == PieceMod::LazyGenius) multiplier = roundPositive(multiplier * LAZY_GENIUS_NUMBER_MULTIPLIER);
            chips *= multiplier;
        }
        if (effectsEnabled && slot.mod == SquareMod::TeamPlayer) chips = 0;
        if (effectsEnabled) {
            for (int direction = 0; direction < 4; ++direction) {
                int nx = at.x + dx[direction], ny = at.y + dy[direction];
                if (nx < 0 || nx >= board.size || ny < 0 || ny >= board.size) continue;
                const Slot& adjacent = board.grid[ny][nx];
                if (adjacent.pieceId != slot.pieceId || adjacent.mod != SquareMod::TeamPlayer) continue;
                int teamMultiplier = TEAM_PLAYER_CHIP_MULTIPLIER;
                if (pieceIsMagicFamily(board, slot.pieceId)) teamMultiplier *= MAGIC_FAMILY_NUMBER_MULTIPLIER;
                if (slot.pieceMod == PieceMod::LazyGenius) teamMultiplier = roundPositive(teamMultiplier * LAZY_GENIUS_NUMBER_MULTIPLIER);
                chips *= teamMultiplier;
                break;
            }
        }
        if (effectsEnabled && slot.pieceMod == PieceMod::United)
            chips = roundPositive(chips * (SCORE_PERCENT_BASE + UNITED_PERCENT) / static_cast<float>(SCORE_PERCENT_BASE));
        if (effectsEnabled && rng && slot.pieceMod == PieceMod::Wordle && isStraightHorizontalFive(board, slot.pieceId)) {
            std::uniform_int_distribution<int> roll(0, WORDLE_ROLL_MAX);
            int outcome = roll(*rng);
            if (outcome >= WORDLE_NOTHING_PERCENT && outcome < WORDLE_NOTHING_PERCENT + WORDLE_CHIPS_PERCENT) chips += WORDLE_EXTRA_CHIPS;
            else if (outcome >= WORDLE_NOTHING_PERCENT + WORDLE_CHIPS_PERCENT) result.multiplier += WORDLE_EXTRA_MULT;
        }
        if (effectsEnabled && !pieceMassiveDebuff[slot.pieceId]) {
            if (pieceTileBuff[slot.pieceId]) chips *= TILE_BUFF_MULTIPLIER;
            if (pieceDebuff[slot.pieceId]) chips = roundPositive(chips * TILE_DEBUFF_PERCENT / static_cast<float>(SCORE_PERCENT_BASE));
        } else if (effectsEnabled && pieceMassiveDebuff[slot.pieceId]) chips = 0;
        result.squareChips[at.y][at.x] = chips;
        result.chips += chips;
    }

    // Completing a line always adds multiplier, whether effect upgrades are enabled or not.
    for (int y = 0; y < board.size; ++y) {
        bool full = true;
        for (int x = 0; x < board.size; ++x)
            if (board.grid[y][x].pieceId == 0) { full = false; break; }
        if (full) ++result.multiplier;
    }
    for (int x = 0; x < board.size; ++x) {
        bool full = true;
        for (int y = 0; y < board.size; ++y)
            if (board.grid[y][x].pieceId == 0) { full = false; break; }
        if (full) ++result.multiplier;
    }
    bool boardFull = board.size > 0;
    for (int y = 0; y < board.size && boardFull; ++y)
        for (int x = 0; x < board.size; ++x)
            if (board.grid[y][x].pieceId == 0) { boardFull = false; break; }
    if (boardFull) result.multiplier += 3;

    if (effectsEnabled) {
        for (const auto& [id, cells] : pieceCellCount) {
            bool lazy = false;
            for (const GridPos& at : result.visitOrder) if (board.grid[at.y][at.x].pieceId == id) {
                lazy = board.grid[at.y][at.x].pieceMod == PieceMod::LazyGenius;
                break;
            }
            (void)cells;
            if (lazy) for (const GridPos& at : result.visitOrder)
                if (board.grid[at.y][at.x].pieceId == id) result.chips -= result.squareChips[at.y][at.x];
        }
        for (int y = 0; y < board.size; ++y) for (int x = 0; x < board.size; ++x) {
            const Slot& slot = board.grid[y][x];
            if (slot.tileEffect == TileEffect::Excel && slot.pieceId != 0) {
                bool rowFull = true, columnFull = true;
                for (int i = 0; i < board.size; ++i) {
                    if (board.grid[y][i].pieceId == 0) rowFull = false;
                    if (board.grid[i][x].pieceId == 0) columnFull = false;
                }
                if (rowFull && columnFull) result.multiplier += TILE_EXCEL_DOUBLE_MULT;
                else if (rowFull || columnFull) result.multiplier += TILE_EXCEL_SINGLE_MULT;
            }
            if (slot.tileEffect == TileEffect::BigBoy && slot.pieceId != 0)
                result.multiplier += pieceCellCount[slot.pieceId] / TILE_BIG_BOY_GROUP_SIZE * TILE_BIG_BOY_MULT_PER_GROUP;
            if (slot.tileEffect == TileEffect::Claustrophobic && x > 0 && y > 0 && x < board.size - 1 && y < board.size - 1) {
                bool surrounded = board.grid[y - 1][x].pieceId && board.grid[y + 1][x].pieceId && board.grid[y][x - 1].pieceId && board.grid[y][x + 1].pieceId;
                if (surrounded) result.multiplier += slot.pieceId ? TILE_CLAUSTRO_FILLED_MULT : TILE_CLAUSTRO_EMPTY_MULT;
            }
        }
        int coupleCount = 0;
        std::unordered_map<int, int> couplesPerPiece;
        for (const GridPos& at : result.visitOrder)
            if (board.grid[at.y][at.x].mod == SquareMod::Couple) ++couplesPerPiece[board.grid[at.y][at.x].pieceId];
        for (const auto& [id, count] : couplesPerPiece) { (void)id; coupleCount += count / 2; }
        if (coupleCount > 0) result.multiplier += coupleCount * (coupleCount - COUPLE_MULTIPLIER_FORMULA_OFFSET);
    }
    result.score = result.chips * result.multiplier;
    return result;
}
