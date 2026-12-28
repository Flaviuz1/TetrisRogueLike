#pragma once
void BoardScene::updateDebugControls(Scenes& scenes, Vector2 mouse) {

            // testing shortcuts
            if (IsKeyPressed(KEY_ONE)) { game.replaceDeckForTesting(CLASSIC_DECK); layoutHand(); }
            if (IsKeyPressed(KEY_TWO)) { game.replaceDeckForTesting(FUNKY_DECK); layoutHand(); }
            if (IsKeyPressed(KEY_B)) {                 // next board size
                game.board.size = game.board.size == MAX_BOARD ? 4 : game.board.size + 1;
                game.board.clear();
                layoutHand();
            }
            if (IsKeyPressed(KEY_L)) {                 // "found a lab on the path"
                scenes.push(std::make_unique<LabScene>(game));
                return;
            }
            // Temporary effect testing. J cycles the target enemy.
            if (IsKeyPressed(KEY_J) && !combat.enemies.empty()) debugTarget = (debugTarget + 1) % static_cast<int>(combat.enemies.size());
            if (IsKeyPressed(KEY_THREE)) combat.addStatus(debugTarget, StatusType::Vulnerable, 3);
            if (IsKeyPressed(KEY_FOUR)) combat.addStatus(debugTarget, StatusType::Weak, 3);
            if (IsKeyPressed(KEY_FIVE)) combat.addStatus(debugTarget, StatusType::Block, 50);
            if (IsKeyPressed(KEY_SIX)) combat.addStatus(debugTarget, StatusType::Enraged, 2);
            if (IsKeyPressed(KEY_SEVEN)) combat.addStatus(debugTarget, StatusType::Sleep);
            if (IsKeyPressed(KEY_EIGHT)) combat.addStatus(debugTarget, StatusType::Charmed);
            if (IsKeyPressed(KEY_NINE)) combat.addStatus(debugTarget, StatusType::Sponge, 2);
            if (IsKeyPressed(KEY_ZERO)) combat.cleanse(debugTarget);
            auto debugPiece = std::find_if(game.hand.begin(), game.hand.end(), [this](const Piece& piece) { return !game.board.has(piece.id); });
            if (IsKeyPressed(KEY_P) && debugPiece != game.hand.end()) {
                debugPiece->mod = static_cast<PieceMod>((static_cast<int>(debugPiece->mod) + 1) % (DEBUG_PIECE_MOD_COUNT + 1));
            }
            if (IsKeyPressed(KEY_C) && debugPiece != game.hand.end()) {
                Piece& piece = *debugPiece;
                SquareMod next = static_cast<SquareMod>((static_cast<int>(piece.cells.front().mod) + 1) % (DEBUG_CELL_MOD_COUNT + 1));
                for (Cell& cell : piece.cells) cell.mod = SquareMod::None;
                piece.cells.front().mod = next;
                if (next == SquareMod::Couple) {
                    for (size_t first = 0; first < piece.cells.size(); ++first) {
                        for (size_t second = first + 1; second < piece.cells.size(); ++second) {
                            Cell& a = piece.cells[first];
                            Cell& b = piece.cells[second];
                            if (std::abs(a.x - b.x) + std::abs(a.y - b.y) == 1) {
                                a.mod = b.mod = SquareMod::Couple;
                                first = piece.cells.size();
                                break;
                            }
                        }
                    }
                } else for (Cell& cell : piece.cells) cell.mod = next;
            }
            if (IsKeyPressed(KEY_T)) {
                Vector2 origin = game.board.origin();
                int x = static_cast<int>((mouse.x - origin.x) / BOARD_SQUARE);
                int y = static_cast<int>((mouse.y - origin.y) / BOARD_SQUARE);
                if (x >= 0 && x < game.board.size && y >= 0 && y < game.board.size) {
                    Slot& slot = game.board.grid[y][x];
                    int next = (static_cast<int>(slot.tileEffect) + 1) % (DEBUG_TILE_MOD_COUNT + 1);
                    slot.tileEffect = static_cast<TileEffect>(next);
                    slot.temporaryTileEffect = slot.tileEffect == TileEffect::Block || slot.tileEffect == TileEffect::Debuff ||
                        slot.tileEffect == TileEffect::MassiveDebuff || slot.tileEffect == TileEffect::Cancel || slot.tileEffect == TileEffect::Thorns;
                    if (slot.tileEffect == TileEffect::Claustrophobic && (x == 0 || y == 0 || x == game.board.size - 1 || y == game.board.size - 1))
                        slot.tileEffect = TileEffect::None;
                }
            }
            if (IsKeyPressed(KEY_U) && !combat.enemies.empty()) {
                debugMove = (debugMove + 1) % DEBUG_MOVE_COUNT;
                Enemy& enemy = combat.enemies[debugTarget];
                EnemyMove move;
                move.type = static_cast<EnemyMoveType>(debugMove);
                move.amount = move.type == EnemyMoveType::Heal ? DEBUG_HEAL_PERCENT : DEBUG_BLOCK_AMOUNT;
                move.all = true;
                move.allyName = "Ally";
                move.allyHp = DEBUG_SUMMON_HP;
                move.allyDamage = DEBUG_SUMMON_DAMAGE;
                if (move.type != EnemyMoveType::MaybeNextTime || enemy.boss) {
                    enemy.moves = {move};
                    enemy.moveIndex = 0;
                }
            }
            if (IsKeyPressed(KEY_Y) && !combat.enemies.empty()) {
                Enemy& enemy = combat.enemies[debugTarget];
                if (!enemy.moves.empty() && (enemy.moves[0].type == EnemyMoveType::Heal || enemy.moves[0].type == EnemyMoveType::Block))
                    enemy.moves[0].all = !enemy.moves[0].all;
            }
            if (IsKeyPressed(KEY_O) && !game.drawPile.empty()) game.drawPile.back().mod = PieceMod::NoTax;
            
}
