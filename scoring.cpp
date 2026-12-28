#pragma once
// Pure scoring rules for in-board, shared, and Levitate cells.
#include "board.cpp"
#include "relic_data.cpp"
#include <algorithm>
#include <cmath>
#include <map>
#include <queue>
#include <random>
#include <unordered_map>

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

struct ScoredCell {
    GridPos at;
    int pieceId = 0;
    SquareMod mod = SquareMod::None;
    PieceMod pieceMod = PieceMod::None;
    int relicBonusChips = 0;
    int depth = 0;
    int chips = 0;
    bool offboard = false;
};
struct ScoreResult {
    int chips = 0;
    int multiplier = 1;
    int score = 0;
    bool holdUnplaced = false;
    int thornsDamage = 0;
    int fullRows = 0;
    int fullColumns = 0;
    std::vector<GridPos> visitOrder;
    std::vector<ScoredCell> cells;
    std::array<std::array<int, MAX_BOARD>, MAX_BOARD> squareChips{};
};

inline bool pieceIsMagicFamily(const Board& board, int id) {
    int cells = 0, effected = 0;
    PieceMod mod = PieceMod::None;
    for (int y = 0; y < board.size; ++y) for (int x = 0; x < board.size; ++x)
        for (int i = 0; i < board.grid[y][x].cellCount(); ++i) {
            CellOccupant cell = board.grid[y][x].occupant(i);
            if (cell.pieceId != id) continue;
            ++cells;
            if (cell.mod != SquareMod::None) ++effected;
            mod = cell.pieceMod;
        }
    for (const OffboardCell& cell : board.offboardCells) if (cell.cell.pieceId == id) {
        ++cells;
        if (cell.cell.mod != SquareMod::None) ++effected;
        mod = cell.cell.pieceMod;
    }
    return cells > 0 && cells == effected && mod == PieceMod::MagicFamily;
}

inline bool isStraightHorizontalFive(const Board& board, int id) {
    int count = 0, minX = MAX_BOARD, maxX = -1, row = -1;
    auto check = [&](int x, int y, int pieceId) {
        if (pieceId != id) return true;
        if (row < 0) row = y;
        if (row != y) return false;
        minX = std::min(minX, x); maxX = std::max(maxX, x); ++count;
        return true;
    };
    for (int y = 0; y < board.size; ++y) for (int x = 0; x < board.size; ++x)
        for (int i = 0; i < board.grid[y][x].cellCount(); ++i)
            if (!check(x, y, board.grid[y][x].occupant(i).pieceId)) return false;
    for (const OffboardCell& cell : board.offboardCells) if (!check(cell.x, cell.y, cell.cell.pieceId)) return false;
    return count == WORDLE_CELLS && maxX - minX + 1 == WORDLE_CELLS;
}

inline ScoreResult calculateScore(const Board& board, std::mt19937* rng = nullptr, bool effectsEnabled = true,
                                  const std::vector<std::string>* relics = nullptr, int fightTurn = 0,
                                  const RelicData* relicData = nullptr) {
    ScoreResult result;
    auto hasRelic = [relics](const char* id) { return relics && std::find(relics->begin(), relics->end(), id) != relics->end(); };
    auto relicValue = [relicData](const char* id, int fallback) {
        return relicData && relicData->relics.contains(id) ? relicData->get(id).value : fallback;
    };
    for (int y = 0; y < board.size; ++y) for (int x = 0; x < board.size; ++x) {
        const Slot& slot = board.grid[y][x];
        for (int i = 0; i < slot.cellCount(); ++i) {
            CellOccupant cell = slot.occupant(i);
            result.cells.push_back({{x,y}, cell.pieceId, cell.mod, cell.pieceMod, cell.relicBonusChips, 0, 0, false});
        }
        if (slot.filled()) result.visitOrder.push_back({x,y});
        if (slot.filled() && effectsEnabled && slot.tileEffect == TileEffect::HoldEm) result.holdUnplaced = true;
        if (slot.filled() && effectsEnabled && slot.tileEffect == TileEffect::Thorns) result.thornsDamage += TILE_THORNS_DAMAGE;
    }
    for (const OffboardCell& cell : board.offboardCells)
        result.cells.push_back({{cell.x,cell.y},cell.cell.pieceId,cell.cell.mod,cell.cell.pieceMod,cell.cell.relicBonusChips,0,0,true});

    std::sort(result.visitOrder.begin(), result.visitOrder.end(), [](GridPos a, GridPos b) { return a.y == b.y ? a.x < b.x : a.y < b.y; });
    std::map<std::pair<int,int>, int> coordinateIndex;
    std::vector<GridPos> coordinates;
    for (const ScoredCell& cell : result.cells) {
        auto key = std::make_pair(cell.at.x, cell.at.y);
        if (!coordinateIndex.contains(key)) { coordinateIndex[key] = static_cast<int>(coordinates.size()); coordinates.push_back(cell.at); }
    }
    std::sort(coordinates.begin(), coordinates.end(), [](GridPos a, GridPos b) { return a.y == b.y ? a.x < b.x : a.y < b.y; });
    coordinateIndex.clear();
    for (int i = 0; i < static_cast<int>(coordinates.size()); ++i) coordinateIndex[{coordinates[i].x, coordinates[i].y}] = i;
    std::vector<int> depth(coordinates.size(), -1);
    constexpr int dx[] = {1,-1,0,0};
    constexpr int dy[] = {0,0,1,-1};
    for (int start = 0; start < static_cast<int>(coordinates.size()); ++start) {
        if (depth[start] >= 0) continue;
        std::queue<int> pending;
        pending.push(start); depth[start] = 0;
        while (!pending.empty()) {
            int current = pending.front(); pending.pop();
            GridPos at = coordinates[current];
            for (int direction = 0; direction < 4; ++direction) {
                auto found = coordinateIndex.find({at.x + dx[direction], at.y + dy[direction]});
                if (found == coordinateIndex.end() || depth[found->second] >= 0) continue;
                depth[found->second] = depth[current] + 1;
                pending.push(found->second);
            }
        }
    }
    std::unordered_map<int,int> pieceCellCount;
    std::unordered_map<int,bool> pieceTileBuff, pieceDebuff, pieceMassiveDebuff;
    for (ScoredCell& cell : result.cells) {
        cell.depth = depth[coordinateIndex[{cell.at.x,cell.at.y}]];
        ++pieceCellCount[cell.pieceId];
        if (!cell.offboard) {
            const Slot& tile = board.grid[cell.at.y][cell.at.x];
            if (tile.tileEffect == TileEffect::Buff) pieceTileBuff[cell.pieceId] = true;
            if (tile.tileEffect == TileEffect::Debuff) pieceDebuff[cell.pieceId] = true;
            if (tile.tileEffect == TileEffect::MassiveDebuff) pieceMassiveDebuff[cell.pieceId] = true;
        }
    }

    for (ScoredCell& cell : result.cells) {
        int chips = CHIPS_PER_SQUARE + CHIPS_PER_STEP * cell.depth + cell.relicBonusChips;
        int pieceCells = pieceCellCount[cell.pieceId];
        if (hasRelic("blueprint") && pieceCells >= 4) chips += relicValue("blueprint", 4);
        if (hasRelic("small_piece_policy") && pieceCells <= 2) chips += relicValue("small_piece_policy", 5);
        if (hasRelic("edge_runner") && !cell.offboard &&
            (cell.at.x == 0 || cell.at.y == 0 || cell.at.x == board.size - 1 || cell.at.y == board.size - 1)) chips += relicValue("edge_runner", 3);
        if (hasRelic("wide_load")) {
            int minX = MAX_BOARD, maxX = -1;
            for (const ScoredCell& other : result.cells) if (other.pieceId == cell.pieceId) { minX = std::min(minX, other.at.x); maxX = std::max(maxX, other.at.x); }
            if (maxX - minX + 1 >= 3) chips += relicValue("wide_load", 2);
        }
        if (effectsEnabled && cell.mod == SquareMod::Strong) {
            int multiplier = STRONG_CHIP_MULTIPLIER;
            if (pieceIsMagicFamily(board, cell.pieceId)) multiplier *= MAGIC_FAMILY_NUMBER_MULTIPLIER;
            if (cell.pieceMod == PieceMod::LazyGenius) multiplier = roundPositive(multiplier * LAZY_GENIUS_NUMBER_MULTIPLIER);
            chips *= multiplier;
        }
        if (effectsEnabled && cell.mod == SquareMod::TeamPlayer) chips = 0;
        if (effectsEnabled) {
            for (const ScoredCell& neighbor : result.cells) {
                if (neighbor.pieceId != cell.pieceId || neighbor.mod != SquareMod::TeamPlayer ||
                    std::abs(neighbor.at.x-cell.at.x) + std::abs(neighbor.at.y-cell.at.y) != 1) continue;
                int multiplier = TEAM_PLAYER_CHIP_MULTIPLIER;
                if (pieceIsMagicFamily(board, cell.pieceId)) multiplier *= MAGIC_FAMILY_NUMBER_MULTIPLIER;
                if (cell.pieceMod == PieceMod::LazyGenius) multiplier = roundPositive(multiplier * LAZY_GENIUS_NUMBER_MULTIPLIER);
                chips *= multiplier;
                break;
            }
        }
        if (effectsEnabled && cell.pieceMod == PieceMod::United)
            chips = roundPositive(chips * (SCORE_PERCENT_BASE + UNITED_PERCENT) / static_cast<float>(SCORE_PERCENT_BASE));
        if (effectsEnabled && rng && cell.pieceMod == PieceMod::Wordle && isStraightHorizontalFive(board, cell.pieceId)) {
            std::uniform_int_distribution<int> roll(0, WORDLE_ROLL_MAX);
            int outcome = roll(*rng);
            if (outcome >= WORDLE_NOTHING_PERCENT && outcome < WORDLE_NOTHING_PERCENT + WORDLE_CHIPS_PERCENT) chips += WORDLE_EXTRA_CHIPS;
            else if (outcome >= WORDLE_NOTHING_PERCENT + WORDLE_CHIPS_PERCENT) result.multiplier += WORDLE_EXTRA_MULT;
        }
        if (effectsEnabled && !pieceMassiveDebuff[cell.pieceId]) {
            if (pieceTileBuff[cell.pieceId]) chips *= TILE_BUFF_MULTIPLIER;
            if (pieceDebuff[cell.pieceId]) chips = roundPositive(chips * TILE_DEBUFF_PERCENT / static_cast<float>(SCORE_PERCENT_BASE));
        } else if (effectsEnabled && pieceMassiveDebuff[cell.pieceId]) chips = 0;
        if (effectsEnabled && cell.pieceMod == PieceMod::LazyGenius) chips = 0;
        cell.chips = chips;
        result.chips += chips;
        if (!cell.offboard) result.squareChips[cell.at.y][cell.at.x] += chips;
    }

    int coveredCorners = 0;
    for (GridPos at : result.visitOrder) {
        if ((at.x == 0 || at.x == board.size-1) && (at.y == 0 || at.y == board.size-1)) ++coveredCorners;
        bool rowFull = true, columnFull = true;
        for (int i = 0; i < board.size; ++i) {
            if (!board.grid[at.y][i].filled()) rowFull = false;
            if (!board.grid[i][at.x].filled()) columnFull = false;
        }
        if (effectsEnabled && board.grid[at.y][at.x].tileEffect == TileEffect::Excel) {
            if (rowFull && columnFull) result.multiplier += TILE_EXCEL_DOUBLE_MULT;
            else if (rowFull || columnFull) result.multiplier += TILE_EXCEL_SINGLE_MULT;
        }
        const Slot& slot = board.grid[at.y][at.x];
        if (effectsEnabled && slot.tileEffect == TileEffect::BigBoy) {
            std::unordered_map<int,bool> piecesOnTile;
            for (int i = 0; i < slot.cellCount(); ++i) piecesOnTile[slot.occupant(i).pieceId] = true;
            for (const auto& [id, unused] : piecesOnTile) {
                (void)unused;
                result.multiplier += pieceCellCount[id] / TILE_BIG_BOY_GROUP_SIZE * TILE_BIG_BOY_MULT_PER_GROUP;
            }
        }
    }
    if (hasRelic("corner_office")) result.chips += coveredCorners * relicValue("corner_office", 3);

    for (int y = 0; y < board.size; ++y) {
        bool full = true;
        for (int x = 0; x < board.size; ++x) if (!board.grid[y][x].filled()) { full = false; break; }
        if (full) { ++result.multiplier; ++result.fullRows; }
    }
    for (int x = 0; x < board.size; ++x) {
        bool full = true;
        for (int y = 0; y < board.size; ++y) if (!board.grid[y][x].filled()) { full = false; break; }
        if (full) { ++result.multiplier; ++result.fullColumns; }
    }
    bool boardFull = board.size > 0;
    for (int y = 0; y < board.size && boardFull; ++y) for (int x = 0; x < board.size; ++x)
        if (!board.grid[y][x].filled()) { boardFull = false; break; }
    if (boardFull) result.multiplier += 3;
    if (boardFull && hasRelic("tight_fit")) result.multiplier += relicValue("tight_fit", 3);
    if (hasRelic("ruler")) result.chips += result.fullRows * relicValue("ruler", 10);
    if (hasRelic("long_line")) result.multiplier += (result.fullRows + result.fullColumns) * relicValue("long_line", 2);
    if (hasRelic("first_strike") && fightTurn == 0) result.chips += relicValue("first_strike", 25);
    if (hasRelic("snowball")) result.multiplier += std::min(relicValue("snowball", 5), fightTurn + 1);
    int placedPieces = static_cast<int>(pieceCellCount.size());
    if (hasRelic("minimalist") && placedPieces <= 2) result.multiplier += relicValue("minimalist", 2);
    if (hasRelic("full_house") && placedPieces >= 4) result.multiplier += relicValue("full_house", 2);
    if (hasRelic("single_square")) for (const auto& [id, count] : pieceCellCount) { (void)id; if (count == 1) result.chips += relicValue("single_square", 8); }
    if (hasRelic("open_book")) {
        bool emptyRow = false;
        for (int y = 0; y < board.size; ++y) {
            bool empty = true;
            for (int x = 0; x < board.size; ++x) if (board.grid[y][x].filled()) empty = false;
            emptyRow = emptyRow || empty;
        }
        if (emptyRow) result.multiplier += relicValue("open_book", 2);
    }
    if (hasRelic("symmetry")) {
        bool symmetric = true, occupied = false;
        for (int y = 0; y < board.size; ++y) for (int x = 0; x < board.size; ++x) {
            occupied = occupied || board.grid[y][x].filled();
            if (board.grid[y][x].filled() != board.grid[y][board.size-1-x].filled()) symmetric = false;
        }
        if (occupied && symmetric) result.multiplier += relicValue("symmetry", 3);
    }
    if (effectsEnabled) {
        int couples = 0;
        std::unordered_map<int,int> pairs;
        for (const ScoredCell& cell : result.cells) if (cell.mod == SquareMod::Couple) ++pairs[cell.pieceId];
        for (const auto& [id, count] : pairs) { (void)id; couples += count / 2; }
        if (couples > 0) result.multiplier += couples * (couples - COUPLE_MULTIPLIER_FORMULA_OFFSET);
        for (GridPos at : result.visitOrder) {
            const Slot& slot = board.grid[at.y][at.x];
            if (slot.tileEffect != TileEffect::Claustrophobic || at.x == 0 || at.y == 0 || at.x == board.size-1 || at.y == board.size-1) continue;
            bool surrounded = board.grid[at.y-1][at.x].filled() && board.grid[at.y+1][at.x].filled() &&
                board.grid[at.y][at.x-1].filled() && board.grid[at.y][at.x+1].filled();
            if (surrounded) result.multiplier += TILE_CLAUSTRO_FILLED_MULT;
        }
        for (int y = 1; y < board.size-1; ++y) for (int x = 1; x < board.size-1; ++x) {
            const Slot& slot = board.grid[y][x];
            if (slot.tileEffect != TileEffect::Claustrophobic) continue;
            bool surrounded = board.grid[y-1][x].filled() && board.grid[y+1][x].filled() && board.grid[y][x-1].filled() && board.grid[y][x+1].filled();
            if (surrounded && !slot.filled()) result.multiplier += TILE_CLAUSTRO_EMPTY_MULT;
        }
    }
    result.score = result.chips * result.multiplier;
    return result;
}
