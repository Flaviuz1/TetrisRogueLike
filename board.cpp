#pragma once
// The play grid. Tile data and each piece cell occupying that tile are separate.
#include "piece.cpp"
#include "layout.cpp"
#include <array>
#include <vector>

enum class TileEffect { None, Buff, Claustrophobic, Excel, HoldEm, BigBoy, Stack, Mad, Bath, HardWork, Block, Debuff, MassiveDebuff, Cancel, Thorns };
constexpr float TILE_EFFECT_MARKER_RADIUS = 7.0f;
constexpr float TILE_EFFECT_MARKER_INSET = 6.0f;
constexpr int TILE_STACK_CAPACITY_BONUS = 1;
constexpr int TILE_OCCUPANT_BASE_CAPACITY = 1;
constexpr int TILE_MAX_OCCUPANTS = 3;
constexpr int LEVITATE_OUTSIDE_DISTANCE = 1;

inline const char* tileEffectLabel(TileEffect effect) {
    switch (effect) {
    case TileEffect::None: return "";
    case TileEffect::Buff: return "Buff";
    case TileEffect::Claustrophobic: return "Claustro";
    case TileEffect::Excel: return "Excel";
    case TileEffect::HoldEm: return "Hold'em";
    case TileEffect::BigBoy: return "Big Boy";
    case TileEffect::Stack: return "Stack";
    case TileEffect::Mad: return "Mad";
    case TileEffect::Bath: return "Bath";
    case TileEffect::HardWork: return "Hard Work";
    case TileEffect::Block: return "Blocked";
    case TileEffect::Debuff: return "Debuff";
    case TileEffect::MassiveDebuff: return "Massive";
    case TileEffect::Cancel: return "Cancel";
    case TileEffect::Thorns: return "Thorns";
    }
    return "";
}

const int MAX_BOARD = 7;

struct CellOccupant {
    int pieceId = 0;
    SquareMod mod = SquareMod::None;
    PieceMod pieceMod = PieceMod::None;
    int relicBonusChips = 0;
};

struct Slot {
    int pieceId = 0;
    SquareMod mod = SquareMod::None;
    PieceMod pieceMod = PieceMod::None;
    int relicBonusChips = 0;
    std::array<CellOccupant, TILE_MAX_OCCUPANTS - 1> extra{};
    int extraCount = 0;
    TileEffect tileEffect = TileEffect::None;
    bool temporaryTileEffect = false;

    int cellCount() const { return (pieceId != 0 ? 1 : 0) + extraCount; }
    bool filled() const { return cellCount() > 0; }
    bool contains(int id) const {
        if (pieceId == id && id != 0) return true;
        for (int i = 0; i < extraCount; ++i) if (extra[i].pieceId == id) return true;
        return false;
    }
    CellOccupant occupant(int index) const {
        if (index == 0) return {pieceId, mod, pieceMod, relicBonusChips};
        return extra[index - 1];
    }
    bool hasPhantom() const {
        if (pieceId != 0 && mod == SquareMod::Phantom) return true;
        for (int i = 0; i < extraCount; ++i) if (extra[i].mod == SquareMod::Phantom) return true;
        return false;
    }
    void add(CellOccupant cell) {
        if (pieceId == 0) {
            pieceId = cell.pieceId; mod = cell.mod; pieceMod = cell.pieceMod; relicBonusChips = cell.relicBonusChips;
        } else if (extraCount < static_cast<int>(extra.size())) extra[extraCount++] = cell;
    }
    void remove(int id) {
        if (pieceId == id) {
            if (extraCount > 0) {
                CellOccupant next = extra[0];
                pieceId = next.pieceId; mod = next.mod; pieceMod = next.pieceMod; relicBonusChips = next.relicBonusChips;
                for (int i = 1; i < extraCount; ++i) extra[i - 1] = extra[i];
                extra[--extraCount] = {};
            } else { pieceId = 0; mod = SquareMod::None; pieceMod = PieceMod::None; relicBonusChips = 0; }
        } else for (int i = 0; i < extraCount; ++i) if (extra[i].pieceId == id) {
            for (int j = i + 1; j < extraCount; ++j) extra[j - 1] = extra[j];
            extra[--extraCount] = {};
            break;
        }
    }
    void clearCells() { pieceId = 0; mod = SquareMod::None; pieceMod = PieceMod::None; relicBonusChips = 0; extra = {}; extraCount = 0; }
};

struct OffboardCell {
    int x = 0;
    int y = 0;
    CellOccupant cell;
};

struct Board {
    int size = 4;
    std::array<std::array<Slot, MAX_BOARD>, MAX_BOARD> grid{};
    std::vector<OffboardCell> offboardCells;

    Vector2 origin() const {
        float half = size * BOARD_SQUARE / 2;
        return { BOARD_CENTER_X - half, BOARD_CENTER_Y - half };
    }
    int capacity(const Slot& slot, SquareMod incoming) const {
        bool stack = slot.tileEffect == TileEffect::Stack;
        bool phantom = slot.hasPhantom() || incoming == SquareMod::Phantom;
        int result = TILE_OCCUPANT_BASE_CAPACITY + ((stack || phantom) ? TILE_STACK_CAPACITY_BONUS : 0);
        if (stack && phantom) result = TILE_MAX_OCCUPANTS;
        return result;
    }
    bool canPlace(const Piece& piece, GridPos at, bool tileEffectsEnabled = true) const {
        if (piece.cannotPlaceThisTurn) return false;
        bool hasInsideCell = false;
        for (const Cell& cell : piece.cells) {
            int x = at.x + cell.x, y = at.y + cell.y;
            bool inside = x >= 0 && x < size && y >= 0 && y < size;
            if (!inside) {
                if (cell.mod != SquareMod::Levitate || x < -LEVITATE_OUTSIDE_DISTANCE || x >= size + LEVITATE_OUTSIDE_DISTANCE ||
                    y < -LEVITATE_OUTSIDE_DISTANCE || y >= size + LEVITATE_OUTSIDE_DISTANCE) return false;
                for (const OffboardCell& other : offboardCells) if (other.x == x && other.y == y) return false;
                continue;
            }
            hasInsideCell = true;
            const Slot& slot = grid[y][x];
            if (tileEffectsEnabled && slot.tileEffect == TileEffect::Block) return false;
            if (slot.contains(piece.id)) return false;
            for (int i = 0; i < slot.cellCount(); ++i) if (slot.occupant(i).pieceId == piece.id) return false;
            if (slot.cellCount() >= capacity(slot, cell.mod)) return false;
        }
        return hasInsideCell;
    }
    bool setTileEffect(GridPos at, TileEffect effect, bool temporary = false) {
        if (at.x < 0 || at.x >= size || at.y < 0 || at.y >= size) return false;
        if (grid[at.y][at.x].tileEffect != TileEffect::None) return false;
        if (effect == TileEffect::Claustrophobic && (at.x == 0 || at.y == 0 || at.x == size - 1 || at.y == size - 1)) return false;
        grid[at.y][at.x].tileEffect = effect;
        grid[at.y][at.x].temporaryTileEffect = temporary;
        return true;
    }
    void place(const Piece& piece, GridPos at) {
        for (const Cell& cell : piece.cells) {
            int x = at.x + cell.x, y = at.y + cell.y;
            CellOccupant occupied{piece.id, cell.mod, piece.mod, piece.relicBonusChips};
            if (x < 0 || x >= size || y < 0 || y >= size) offboardCells.push_back({x, y, occupied});
            else grid[y][x].add(occupied);
        }
    }
    void remove(int id) {
        for (auto& row : grid) for (Slot& slot : row) slot.remove(id);
        std::erase_if(offboardCells, [id](const OffboardCell& cell) { return cell.cell.pieceId == id; });
    }
    bool has(int id) const {
        for (const auto& row : grid) for (const Slot& slot : row) if (slot.contains(id)) return true;
        for (const OffboardCell& cell : offboardCells) if (cell.cell.pieceId == id) return true;
        return false;
    }
    void clearPieces() {
        for (auto& row : grid) for (Slot& slot : row) slot.clearCells();
        offboardCells.clear();
    }
    void clearTemporaryTileEffects() {
        for (auto& row : grid) for (auto& slot : row)
            if (slot.temporaryTileEffect) { slot.tileEffect = TileEffect::None; slot.temporaryTileEffect = false; }
    }
    void clear() { grid = {}; offboardCells.clear(); }
    void draw() const {
        Vector2 o = origin();
        for (int y = 0; y < size; y++) for (int x = 0; x < size; x++) {
            Rectangle r{o.x + x * BOARD_SQUARE, o.y + y * BOARD_SQUARE, BOARD_SQUARE, BOARD_SQUARE};
            DrawRectangleRec(r, Fade(LIGHTGRAY, 0.2f));
            DrawRectangleLinesEx(r, 3, BLACK);
            if (grid[y][x].tileEffect != TileEffect::None) {
                bool debuff = grid[y][x].tileEffect == TileEffect::Block || grid[y][x].tileEffect == TileEffect::Debuff ||
                    grid[y][x].tileEffect == TileEffect::MassiveDebuff || grid[y][x].tileEffect == TileEffect::Cancel ||
                    grid[y][x].tileEffect == TileEffect::Thorns;
                Vector2 marker{r.x + r.width - TILE_EFFECT_MARKER_INSET, r.y + r.height - TILE_EFFECT_MARKER_INSET};
                DrawCircleV(marker, TILE_EFFECT_MARKER_RADIUS, debuff ? RED : PURPLE);
                DrawCircleLines(static_cast<int>(marker.x), static_cast<int>(marker.y), TILE_EFFECT_MARKER_RADIUS, WHITE);
            }
        }
    }
};
