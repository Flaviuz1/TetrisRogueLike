#pragma once
std::string BoardScene::tileDescription(TileEffect effect) const {
        switch (effect) {
        case TileEffect::None: return {};
        case TileEffect::Buff: return "Tile - Buff: doubles the covering piece's chips.";
        case TileEffect::Claustrophobic: return "Tile - Claustrophobic: when all four neighbours are filled, this adds +2 mult if filled or +5 if empty.";
        case TileEffect::Excel: return "Tile - Excel: adds +1 mult for one full line through this tile, or +3 if its row and column are both full.";
        case TileEffect::HoldEm: return "Tile - Hold'em: if covered while at least two pieces are unplaced, keep the unplaced pieces and draw the normal amount.";
        case TileEffect::BigBoy: return "Tile - Big Boy: adds +1 mult for every four cells in the covering piece.";
        case TileEffect::Stack: return "Tile - Stack: holds cells from two different pieces; with Phantom it can hold three.";
        case TileEffect::Mad: return "Tile - Mad: gives 3 Vulnerable to a random living enemy when covered.";
        case TileEffect::Bath: return "Tile - Bath: gives 1 Sponge to all enemies when covered.";
        case TileEffect::HardWork: return "Tile - Hard Work: gives 2 Weak to a random living enemy when covered.";
        case TileEffect::Block: return "Tile - Block: pieces cannot be placed on this tile for this turn.";
        case TileEffect::Debuff: return "Tile - Debuff: the covering piece scores half chips for this turn.";
        case TileEffect::MassiveDebuff: return "Tile - Massive Debuff: the covering piece scores no chips, but its effects still trigger.";
        case TileEffect::Cancel: return "Tile - Cancel: the covering cell's effect does not trigger.";
        case TileEffect::Thorns: return "Tile - Thorns: costs the player 20 HP when covered at turn end.";
        }
        return {};
    }
std::string BoardScene::pieceDescription(PieceMod effect) const {
        switch (effect) {
        case PieceMod::None: return {};
        case PieceMod::MagicFamily: return "Piece - Magic Family: if every cell has an effect, doubles numeric cell effects. Yes/no effects and Couple are unchanged.";
        case PieceMod::United: return "Piece - United: adds 25% chips to this piece.";
        case PieceMod::LazyGenius: return "Piece - Lazy Genius: scores 0 chips; numeric effects on its cells are multiplied by 1.5.";
        case PieceMod::Wordle: return "Piece - Wordle: a horizontal straight five rolls once per cell: 70% nothing, 25% +3 chips, 5% +1 mult.";
        case PieceMod::NoTax: return "Piece - No Tax: draws one extra piece when this piece is drawn.";
        case PieceMod::Vodka: return "Piece - Vodka: cleanses a random enemy when scored.";
        case PieceMod::Bribe: return "Piece - Bribe: gives Traitor to a random enemy when scored.";
        }
        return {};
    }
std::string BoardScene::cellDescription(SquareMod effect) const {
        switch (effect) {
        case SquareMod::None: return {};
        case SquareMod::Strong: return "Cell - Strong: doubles this cell's chips.";
        case SquareMod::TeamPlayer: return "Cell - Team Player: this cell scores 0; orthogonally adjacent cells of the same piece score double.";
        case SquareMod::Couple: return "Cell - Couple: two adjacent Couple cells count as one couple. Each pair of couples adds n*(n-1) mult.";
        case SquareMod::Charisma: return "Cell - Charisma: 10% chance to Charm a random living enemy when scored.";
        case SquareMod::BleedingEdge: return "Cell - Bleeding Edge: gives 1 Vulnerable to every living enemy when scored.";
        case SquareMod::SleepingPills: return "Cell - Sleeping Pills: 50% chance to Sleep a random living enemy when scored.";
        case SquareMod::PackOf6: return "Cell - Pack of 6: cleanses all enemy buffs when scored.";
        case SquareMod::Phantom: return "Cell - Phantom: this tile can hold one cell from another piece.";
        case SquareMod::Levitate: return "Cell - Levitate: this cell may sit one tile outside the board and still scores.";
        }
        return {};
    }
std::string BoardScene::statusDescription(StatusType type) const {
        switch (type) {
        case StatusType::Enraged: return "Enraged: damage is multiplied by 1 + 0.5 times its amount for the whole fight.";
        case StatusType::Block: return "Block: absorbs damage before HP and is removed after the player's next attack.";
        case StatusType::Piercing: return "Piercing: the next attack is unblockable and ignores the combined attack total.";
        case StatusType::Tricky: return "Tricky: hides this enemy's next intention.";
        case StatusType::Vulnerable: return "Vulnerable: this enemy takes 50% more damage. Its amount ticks down by 1 each turn.";
        case StatusType::Weak: return "Weak: this enemy deals 50% less damage. Its amount ticks down by 1 each turn.";
        case StatusType::Sponge: return "Sponge: this enemy cannot receive new effects, healing, or Block. Existing statuses still tick.";
        case StatusType::Sleep: return "Sleep: skips the next move; that move remains queued for after Sleep ends.";
        case StatusType::Charmed: return "Charmed: attacks are spread over the other enemies (or itself if alone); healing goes to the player.";
        case StatusType::Traitor: return "Traitor: when this enemy dies, overkill is doubled and spread over the other enemies.";
        }
        return {};
    }
std::vector<std::string> BoardScene::enemyHoverLabels(const Enemy& enemy) const {
        std::vector<std::string> labels;
        if (enemy.has(StatusType::Tricky)) {
            labels.push_back("Intention: hidden by Tricky.");
        } else if (enemy.moves.empty()) {
            labels.push_back("Intention - Attack: this enemy deals its shown damage to the player as part of the combined attack.");
        } else {
            const EnemyMove& move = enemy.moves[enemy.moveIndex % enemy.moves.size()];
            switch (move.type) {
            case EnemyMoveType::Attack:
                labels.push_back("Intention - Attack: this enemy deals its shown damage to the player as part of the combined attack.");
                break;
            case EnemyMoveType::Heal:
                labels.push_back(move.all ? "Intention - Heal: restores " + std::to_string(move.amount) + "% of each living enemy's max HP." :
                    "Intention - Heal: restores " + std::to_string(move.amount) + "% of one ally's max HP.");
                if (enemy.has(StatusType::Charmed)) labels.push_back("Because this enemy is Charmed, its heal goes to the player instead.");
                break;
            case EnemyMoveType::Block:
                labels.push_back(move.all ? "Intention - Block: gives " + std::to_string(move.amount) + " Block to all living enemies." :
                    "Intention - Block: gives " + std::to_string(move.amount) + " Block to itself.");
                labels.push_back(statusDescription(StatusType::Block));
                break;
            case EnemyMoveType::LovingMother:
                labels.push_back("Intention - Loving Mother: summons its configured ally if fewer than 3 enemies are alive.");
                break;
            case EnemyMoveType::WhateverItTakes:
                labels.push_back("Intention - Whatever It Takes: this enemy gains 1 Vulnerable, 1 Weak, and Piercing.");
                labels.push_back("Vulnerable (1): " + statusDescription(StatusType::Vulnerable));
                labels.push_back("Weak (1): " + statusDescription(StatusType::Weak));
                labels.push_back("Piercing: " + statusDescription(StatusType::Piercing));
                break;
            case EnemyMoveType::NotHere:
                labels.push_back("Intention - Not Here: blocks a random board tile for the next turn.");
                labels.push_back("Tile Block: pieces cannot be placed on that tile for the turn.");
                break;
            case EnemyMoveType::NotThat:
                labels.push_back("Intention - Not That: after the next draw, one random piece in hand cannot be placed and is discarded normally.");
                break;
            case EnemyMoveType::MaybeNextTime:
                labels.push_back("Intention - Maybe Next Time: piece, cell, and tile effects are disabled for the next turn.");
                break;
            }
        }
        for (const Status& status : enemy.statuses) {
            std::string active = "Active - ";
            active += status.label();
            if (!status.isOnOff()) active += " (" + std::to_string(status.amount) + ")";
            active += ": ";
            active += statusDescription(status.type);
            labels.push_back(std::move(active));
        }
        return labels;
    }
std::vector<std::string> BoardScene::hoveredEffectLabels() const {
        std::vector<std::string> labels;
        Vector2 mouse = GetMousePosition();
        for (size_t i = 0; i < combat.enemies.size(); ++i) {
            Rectangle enemyBox{ENEMY_START_X + static_cast<float>(i) * (ENEMY_BOX_W + ENEMY_GAP), ENEMY_START_Y, ENEMY_BOX_W, ENEMY_BOX_H};
            if (CheckCollisionPointRec(mouse, enemyBox)) return enemyHoverLabels(combat.enemies[i]);
        }
        bool boardHovered = false;
        Vector2 origin = game.board.origin();
        int boardX = static_cast<int>(std::floor((mouse.x - origin.x) / BOARD_SQUARE));
        int boardY = static_cast<int>(std::floor((mouse.y - origin.y) / BOARD_SQUARE));
        boardHovered = boardX >= 0 && boardX < game.board.size && boardY >= 0 && boardY < game.board.size;
        if (boardHovered) {
            const Slot& slot = game.board.grid[boardY][boardX];
            if (slot.tileEffect != TileEffect::None) labels.push_back(tileDescription(slot.tileEffect));
            if (slot.pieceId != 0) {
                std::string piece = pieceDescription(slot.pieceMod);
                std::string cell = cellDescription(slot.mod);
                if (!piece.empty()) labels.push_back(std::move(piece));
                if (!cell.empty()) labels.push_back(std::move(cell));
            } else {
                for (auto it = game.hand.rbegin(); it != game.hand.rend(); ++it) {
                    if (!it->contains(mouse)) continue;
                    std::string piece = pieceDescription(it->mod);
                    if (!piece.empty()) labels.push_back(std::move(piece));
                    int localX = static_cast<int>(std::floor((mouse.x - it->pos.x) / it->size));
                    int localY = static_cast<int>(std::floor((mouse.y - it->pos.y) / it->size));
                    for (const Cell& cell : it->cells)
                        if (cell.x == localX && cell.y == localY) {
                            std::string description = cellDescription(cell.mod);
                            if (!description.empty()) labels.push_back(std::move(description));
                            break;
                        }
                    break;
                }
            }
        } else {
            for (auto it = game.hand.rbegin(); it != game.hand.rend(); ++it) {
                if (!it->contains(mouse)) continue;
                std::string piece = pieceDescription(it->mod);
                if (!piece.empty()) labels.push_back(std::move(piece));
                int localX = static_cast<int>(std::floor((mouse.x - it->pos.x) / it->size));
                int localY = static_cast<int>(std::floor((mouse.y - it->pos.y) / it->size));
                for (const Cell& cell : it->cells)
                    if (cell.x == localX && cell.y == localY) {
                        std::string description = cellDescription(cell.mod);
                        if (!description.empty()) labels.push_back(std::move(description));
                        break;
                    }
                break;
            }
        }
        if (!game.effectsEnabled) for (std::string& label : labels) label += " (inactive this turn)";
        return labels;
    }
void BoardScene::drawEffectTooltip() const {
        std::vector<std::string> labels = hoveredEffectLabels();
        if (labels.empty()) return;
        std::vector<std::string> lines;
        int textWidth = EFFECT_TOOLTIP_WIDTH - EFFECT_TOOLTIP_PADDING * 2;
        for (const std::string& label : labels) {
            std::string line;
            size_t start = 0;
            while (start < label.size()) {
                size_t end = label.find(' ', start);
                if (end == std::string::npos) end = label.size();
                std::string word = label.substr(start, end - start);
                std::string proposed = line.empty() ? word : line + " " + word;
                if (!line.empty() && MeasureText(proposed.c_str(), EFFECT_TOOLTIP_FONT_SIZE) > textWidth) {
                    lines.push_back(line);
                    line = word;
                } else line = std::move(proposed);
                start = end + 1;
            }
            if (!line.empty()) lines.push_back(std::move(line));
        }
        int panelHeight = static_cast<int>(lines.size()) * EFFECT_TOOLTIP_LINE_HEIGHT + EFFECT_TOOLTIP_PADDING * 2;
        Vector2 mouse = GetMousePosition();
        float x = mouse.x + EFFECT_TOOLTIP_MOUSE_GAP;
        float y = mouse.y + EFFECT_TOOLTIP_MOUSE_GAP;
        if (x + EFFECT_TOOLTIP_WIDTH > SCREEN_W - EFFECT_TOOLTIP_SCREEN_MARGIN) x = mouse.x - EFFECT_TOOLTIP_WIDTH - EFFECT_TOOLTIP_MOUSE_GAP;
        if (y + panelHeight > SCREEN_H - EFFECT_TOOLTIP_SCREEN_MARGIN) y = SCREEN_H - panelHeight - EFFECT_TOOLTIP_SCREEN_MARGIN;
        x = std::max(static_cast<float>(EFFECT_TOOLTIP_SCREEN_MARGIN), x);
        y = std::max(static_cast<float>(EFFECT_TOOLTIP_SCREEN_MARGIN), y);
        Rectangle panel{x, y, static_cast<float>(EFFECT_TOOLTIP_WIDTH), static_cast<float>(panelHeight)};
        DrawRectangleRec(panel, Fade(BLACK, 0.94f));
        DrawRectangleLinesEx(panel, 2, GOLD);
        for (size_t i = 0; i < lines.size(); ++i)
            DrawText(lines[i].c_str(), static_cast<int>(x + EFFECT_TOOLTIP_PADDING), static_cast<int>(y + EFFECT_TOOLTIP_PADDING + i * EFFECT_TOOLTIP_LINE_HEIGHT), EFFECT_TOOLTIP_FONT_SIZE, WHITE);
    }
