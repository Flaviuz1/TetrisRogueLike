#pragma once
// The play grid. It only knows which piece id sits in each square.
#include "piece.cpp"
#include "layout.cpp"
#include <array>

enum class TileEffect { None, Buff, Claustrophobic, Excel, HoldEm, BigBoy, Mad, Bath, HardWork, Block, Debuff, MassiveDebuff, Cancel, Thorns };
constexpr float TILE_EFFECT_MARKER_RADIUS = 7.0f;
constexpr float TILE_EFFECT_MARKER_INSET = 6.0f;

inline const char* tileEffectLabel(TileEffect effect) {
    switch (effect) {
    case TileEffect::None: return "";
    case TileEffect::Buff: return "Buff";
    case TileEffect::Claustrophobic: return "Claustro";
    case TileEffect::Excel: return "Excel";
    case TileEffect::HoldEm: return "Hold'em";
    case TileEffect::BigBoy: return "Big Boy";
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

// The game is always laid out on this canvas; main.cpp scales it to the window.
const int MAX_BOARD = 7;

struct Slot {
    int pieceId = 0;                   // 0 = empty
    SquareMod mod = SquareMod::None;
    PieceMod pieceMod = PieceMod::None;
    int relicBonusChips = 0;
    TileEffect tileEffect = TileEffect::None;
    bool temporaryTileEffect = false;
};

struct Board {
    int size = 4;                      // grows up to MAX_BOARD
    std::array<std::array<Slot, MAX_BOARD>, MAX_BOARD> grid{};

    Vector2 origin() const {           // top-left corner, board centred on screen
        float half = size * BOARD_SQUARE / 2;
        return { BOARD_CENTER_X - half, BOARD_CENTER_Y - half };
    }
    bool canPlace(const Piece& piece, GridPos at, bool tileEffectsEnabled = true) const {
        if (piece.cannotPlaceThisTurn) return false;
        for (const auto& c : piece.cells) {
            int x = at.x + c.x, y = at.y + c.y;
            if (x < 0 || x >= size || y < 0 || y >= size) return false;
            if (grid[y][x].pieceId != 0 || (tileEffectsEnabled && grid[y][x].tileEffect == TileEffect::Block)) return false;
        }
        return true;
    }
    bool setTileEffect(GridPos at, TileEffect effect, bool temporary = false) {
        if (at.x < 0 || at.x >= size || at.y < 0 || at.y >= size) return false;
        if (grid[at.y][at.x].tileEffect != TileEffect::None) return false;
        if (effect == TileEffect::Claustrophobic && (at.x == 0 || at.y == 0 || at.x == size - 1 || at.y == size - 1)) return false;
        grid[at.y][at.x].tileEffect = effect;
        grid[at.y][at.x].temporaryTileEffect = temporary;
        return true;
    }
    void place(const Piece& piece, GridPos at) {     // call canPlace first
        for (const auto& c : piece.cells) {
            Slot& slot = grid[at.y + c.y][at.x + c.x];
            slot.pieceId = piece.id;
            slot.mod = c.mod;
            slot.pieceMod = piece.mod;
            slot.relicBonusChips = piece.relicBonusChips;
        }
    }
    void remove(int id) {
        for (auto& row : grid)
            for (auto& slot : row)
                if (slot.pieceId == id) { slot.pieceId = 0; slot.mod = SquareMod::None; slot.pieceMod = PieceMod::None; slot.relicBonusChips = 0; }
    }
    bool has(int id) const {
        for (const auto& row : grid)
            for (const auto& slot : row)
                if (slot.pieceId == id) return true;
        return false;
    }
    void clearPieces() {
        for (auto& row : grid) for (auto& slot : row) {
            slot.pieceId = 0;
            slot.mod = SquareMod::None;
            slot.pieceMod = PieceMod::None;
            slot.relicBonusChips = 0;
        }
    }
    void clearTemporaryTileEffects() {
        for (auto& row : grid) for (auto& slot : row)
            if (slot.temporaryTileEffect) { slot.tileEffect = TileEffect::None; slot.temporaryTileEffect = false; }
    }
    void clear() { grid = {}; }
    void draw() const {
        Vector2 o = origin();
        for (int y = 0; y < size; y++)
            for (int x = 0; x < size; x++) {
                Rectangle r{ o.x + x * BOARD_SQUARE, o.y + y * BOARD_SQUARE, BOARD_SQUARE, BOARD_SQUARE };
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
