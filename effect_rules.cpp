#pragma once
void BoardScene::applyScoringEffects() {
        bool cleanseAll = false;
        std::unordered_set<int> vodkaPieces;
        std::unordered_set<int> bribePieces;
        for (int y = 0; y < game.board.size; ++y) for (int x = 0; x < game.board.size; ++x) {
            const Slot& slot = game.board.grid[y][x];
            if (!slot.pieceId) continue;
            if (slot.tileEffect != TileEffect::Cancel && slot.mod == SquareMod::PackOf6) cleanseAll = true;
            if (slot.pieceMod == PieceMod::Vodka) vodkaPieces.insert(slot.pieceId);
            if (slot.pieceMod == PieceMod::Bribe) bribePieces.insert(slot.pieceId);
        }
        if (cleanseAll) for (int i = 0; i < static_cast<int>(combat.enemies.size()); ++i) combat.cleanse(i);
        for (size_t unused = 0; unused < vodkaPieces.size(); ++unused) {
            int target = randomLivingEnemy();
            if (target >= 0) combat.cleanse(target);
        }

        std::vector<std::pair<StatusType, int>> spongeStatuses;
        for (size_t unused = 0; unused < bribePieces.size(); ++unused) {
            int target = randomLivingEnemy();
            if (target >= 0) combat.addStatus(target, StatusType::Traitor);
        }
        for (int y = 0; y < game.board.size; ++y) for (int x = 0; x < game.board.size; ++x) {
            const Slot& slot = game.board.grid[y][x];
            if (!slot.pieceId) continue;
            bool canceled = slot.tileEffect == TileEffect::Cancel;
            if (!canceled) {
                if (slot.mod == SquareMod::BleedingEdge) {
                    int amount = effectChance(slot.pieceId, CELL_BLEEDING_VULNERABLE_AMOUNT);
                    for (int i = 0; i < static_cast<int>(combat.enemies.size()); ++i)
                        if (combat.enemies[i].hp > 0) combat.addStatus(i, StatusType::Vulnerable, amount);
                } else if (slot.mod == SquareMod::Charisma && chance(effectChance(slot.pieceId, CHARISMA_BASE_CHANCE))) {
                    int target = randomLivingEnemy();
                    if (target >= 0) combat.addStatus(target, StatusType::Charmed);
                } else if (slot.mod == SquareMod::SleepingPills && chance(effectChance(slot.pieceId, SLEEPING_PILLS_BASE_CHANCE))) {
                    int target = randomLivingEnemy();
                    if (target >= 0) combat.addStatus(target, StatusType::Sleep);
                }
            }
            if (slot.tileEffect == TileEffect::Mad) {
                int target = randomLivingEnemy();
                if (target >= 0) combat.addStatus(target, StatusType::Vulnerable, TILE_MAD_VULNERABLE);
            } else if (slot.tileEffect == TileEffect::Bath) spongeStatuses.push_back({StatusType::Sponge, TILE_BATH_SPONGE});
            else if (slot.tileEffect == TileEffect::HardWork) {
                int target = randomLivingEnemy();
                if (target >= 0) combat.addStatus(target, StatusType::Weak, TILE_HARD_WORK_WEAK);
            }
        }
        for (const auto& [status, amount] : spongeStatuses)
            for (int i = 0; i < static_cast<int>(combat.enemies.size()); ++i)
                if (combat.enemies[i].hp > 0) combat.addStatus(i, status, amount);
    }
