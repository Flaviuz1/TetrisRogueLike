#include "board.cpp"
#include "combat.cpp"
#include "enemy_data.cpp"
#include "game.cpp"
#include "save_game.cpp"
#include "scoring.cpp"
#include "map.cpp"
#include <cstdlib>
#include <iostream>
#include <cstdio>

void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        std::exit(1);
    }
}

int main() {
    Combat combat;
    Enemy charmed{"Charmed", 100, 100, 40};
    charmed.moves = {{EnemyMoveType::Block, 20}};
    charmed.apply(StatusType::Charmed);
    combat.enemies = {charmed};
    Board board;
    std::vector<Piece> hand;
    std::mt19937 rng{1};
    int hp = 500;
    bool effects = true;
    combat.enemyTurn(hp, board, hand, rng, effects);
    require(combat.enemies[0].moveIndex == 1, "charm consumes a non-attack move");
    require(!combat.enemies[0].has(StatusType::Charmed), "charm clears after consumed move");
    require(combat.enemies[0].amount(StatusType::Block) == 0, "charmed block move fizzles");

    combat.enemies[0].apply(StatusType::Traitor);
    combat.enemies[0].apply(StatusType::Vulnerable, 2);
    combat.cleanse(0);
    require(!combat.enemies[0].has(StatusType::Traitor), "cleanse removes Traitor");
    require(combat.enemies[0].amount(StatusType::Vulnerable) == 2, "cleanse preserves enemy debuffs");

    for (int type = 0; type <= static_cast<int>(StatusType::Traitor); ++type) {
        Enemy statusTarget{"Status target", 100, 100, 10};
        statusTarget.apply(static_cast<StatusType>(type), 2);
        require(statusTarget.has(static_cast<StatusType>(type)), "every status can be applied");
    }
    Enemy ticking{"Ticking", 100, 100, 10};
    ticking.apply(StatusType::Weak, 3);
    ticking.apply(StatusType::Sponge, 2);
    ticking.apply(StatusType::Vulnerable, 1);
    ticking.tickStatuses();
    require(ticking.amount(StatusType::Weak) == 2, "Weak ticks by one");
    require(ticking.amount(StatusType::Sponge) == 1, "Sponge ticks by one");
    require(!ticking.has(StatusType::Vulnerable), "one-turn Vulnerable expires");

    Enemy modifiers{"Modifiers", 100, 100, 20};
    modifiers.apply(StatusType::Weak);
    modifiers.apply(StatusType::Enraged);
    require(modifiers.nextAttackDamage() == 15, "Weak then Enraged scale attack damage");
    modifiers.apply(StatusType::Sponge, 2);
    modifiers.apply(StatusType::Vulnerable);
    require(!modifiers.has(StatusType::Vulnerable), "Sponge blocks new statuses");
    modifiers.remove(StatusType::Sponge);
    modifiers.apply(StatusType::Block, 10);
    modifiers.apply(StatusType::Vulnerable);
    Combat damageCombat;
    damageCombat.enemies = {modifiers};
    damageCombat.damageEnemy(0, 20);
    require(damageCombat.enemies[0].hp == 80, "Vulnerable increases damage and Block absorbs first");
    require(!damageCombat.enemies[0].has(StatusType::Block), "Block is spent by next attack");
    damageCombat.enemies = {{"Dying", 10, 10, 10}, {"Ally", 100, 100, 10}};
    damageCombat.enemies[0].apply(StatusType::Traitor);
    damageCombat.damageEnemy(0, 20);
    require(damageCombat.enemies[1].hp == 80, "Traitor doubles overkill and spreads it");

    Combat sleeping;
    Enemy sleeper{"Sleeper", 100, 100, 10};
    sleeper.moves = {{EnemyMoveType::Attack}};
    sleeper.apply(StatusType::Sleep);
    sleeping.enemies = {sleeper};
    int sleepingHp = 100;
    sleeping.enemyTurn(sleepingHp, board, hand, rng, effects);
    require(sleeping.enemies[0].moveIndex == 0, "Sleep preserves the skipped move");
    require(sleepingHp == 100, "Sleep prevents the enemy attack");

    Board scoreBoard;
    Piece strong;
    strong.id = 1;
    strong.cells = {{0, 0, SquareMod::Strong}};
    scoreBoard.place(strong, {0, 0});
    require(calculateScore(scoreBoard).chips == 4, "Strong doubles cell chips");
    scoreBoard.clearPieces();
    strong.cells = {{0, 0, SquareMod::None}, {1, 0, SquareMod::None}, {2, 0, SquareMod::None}, {3, 0, SquareMod::None}};
    strong.cells[0].mod = SquareMod::TeamPlayer;
    strong.cells[1].mod = SquareMod::None;
    scoreBoard.place(strong, {0, 0});
    require(calculateScore(scoreBoard).chips > 0, "Team Player neighbor scores");
    scoreBoard.clearPieces();
    for (Cell& cell : strong.cells) cell.mod = SquareMod::Couple;
    scoreBoard.place(strong, {0, 0});
    require(calculateScore(scoreBoard).multiplier == 4, "two Couples add two multiplier");

    Board sharedBoard;
    sharedBoard.setTileEffect({0, 0}, TileEffect::Stack);
    Piece stackA; stackA.id = 31; stackA.cells = {{0, 0}};
    Piece stackB; stackB.id = 32; stackB.cells = {{0, 0}};
    require(sharedBoard.canPlace(stackA, {0, 0}), "Stack tile accepts its first cell");
    sharedBoard.place(stackA, {0, 0});
    require(sharedBoard.canPlace(stackB, {0, 0}), "Stack tile accepts a second piece cell");
    sharedBoard.place(stackB, {0, 0});
    require(sharedBoard.grid[0][0].cellCount() == 2, "Stack keeps both piece cells");
    require(calculateScore(sharedBoard).cells.size() == 2, "shared cells both score");
    sharedBoard.remove(stackA.id);
    require(sharedBoard.grid[0][0].cellCount() == 1 && sharedBoard.grid[0][0].pieceId == stackB.id,
            "removing one shared piece preserves the other");
    sharedBoard.clearPieces();
    sharedBoard.setTileEffect({0, 0}, TileEffect::None);
    Piece phantom; phantom.id = 33; phantom.cells = {{0, 0, SquareMod::Phantom}};
    Piece guest; guest.id = 34; guest.cells = {{0, 0}};
    sharedBoard.place(phantom, {0, 0});
    require(sharedBoard.canPlace(guest, {0, 0}), "Phantom cell permits one guest cell");
    sharedBoard.place(guest, {0, 0});
    require(sharedBoard.grid[0][0].cellCount() == 2, "Phantom shared cells persist");
    sharedBoard.setTileEffect({0, 0}, TileEffect::Stack);
    Piece third; third.id = 35; third.cells = {{0, 0}};
    require(sharedBoard.canPlace(third, {0, 0}), "Stack plus Phantom permits a third cell");
    sharedBoard.place(third, {0, 0});
    require(sharedBoard.grid[0][0].cellCount() == 3, "shared tile stores three cells");
    Piece levitating; levitating.id = 36; levitating.cells = {{0, 0}, {1, 0, SquareMod::Levitate}};
    require(sharedBoard.canPlace(levitating, {3, 1}), "Levitate may extend one cell beyond board edge");
    sharedBoard.place(levitating, {3, 1});
    ScoreResult levitateScore = calculateScore(sharedBoard);
    require(levitateScore.cells.size() == 5 && sharedBoard.offboardCells.size() == 1,
            "Levitate cell is stored and scored outside the board");
    require(levitateScore.visitOrder.size() == 2, "offboard cell does not add a board tile to scan order");
    require(!sharedBoard.canPlace(levitating, {3, 1}), "Levitate cells cannot overlap an occupied offboard coordinate");
    Piece invalidLevitate; invalidLevitate.id = 37; invalidLevitate.cells = {{0, 0, SquareMod::Levitate}};
    require(!sharedBoard.canPlace(invalidLevitate, {-1, 0}), "Levitate requires at least one inboard cell");

    std::mt19937 mapRng{0};
    for (int seed = 0; seed < 1000; ++seed) {
        mapRng.seed(static_cast<unsigned int>(seed));
        RunMap map;
        map.generate(mapRng);
        int shops = 0, labs = 0, rests = 0, elites = 0;
        for (const MapNode& node : map.nodes) {
            if (node.type == MapNodeType::Shop) ++shops;
            if (node.type == MapNodeType::Lab) ++labs;
            if (node.type == MapNodeType::Elite) {
                ++elites;
                require(node.floor >= MAP_ELITE_FIRST_FLOOR, "elite does not appear before floor five");
            }
            if (node.type == MapNodeType::Rest && node.floor > 1 && node.floor < MAP_FLOORS) ++rests;
            if (node.floor == 1) require(node.type == MapNodeType::Fight, "map floor one is Fight");
            if (node.floor == MAP_FLOORS) require(node.type == MapNodeType::Rest, "map floor twelve is Rest");
            if (node.floor == MAP_BOSS_FLOOR) require(node.type == MapNodeType::Boss, "map ends with Boss");
            for (int next : node.next) require(map.find(next) != nullptr, "map edge destination exists");
        }
        require(shops >= MAP_MIN_SHOPS && labs >= MAP_MIN_LABS && rests >= MAP_MIN_RANDOM_RESTS,
                "map has minimum node types");
        require(elites > 0, "map includes at least one elite");
    }

    EnemyData data;
    data.load("data/enemies.json");
    require(data.enemies.size() == 40, "four acts each load ten data-driven enemies");
    std::array<bool, static_cast<int>(EnemyEffectType::Cleanse) + 1> foundEffects{};
    bool foundMultiEffectMove = false;
    for (const auto& [id, definition] : data.enemies) {
        (void)id;
        for (const auto* moves : {&definition.moves, &definition.phaseTwoMoves})
            for (const EnemyMove& move : *moves) {
                foundMultiEffectMove = foundMultiEffectMove || move.effects.size() > 1;
                for (const EnemyEffect& effect : move.effects) foundEffects[static_cast<int>(effect.type)] = true;
            }
    }
    require(foundMultiEffectMove, "data supports multiple effects in one move");
    for (bool found : foundEffects) require(found, "every enemy effect type appears in data");
    Enemy boss = data.makeEnemy("a1_boss_1", rng);
    require(boss.boss && !boss.phaseTwoMoves.empty(), "boss has a second move loop");
    Combat bossCombat;
    bossCombat.enemies = {boss};
    bossCombat.damageEnemy(0, boss.maxHp / 2 + 1);
    require(bossCombat.enemies[0].phaseTwoActive, "boss enters phase two below half HP");
    require(std::string(bossCombat.enemies[0].intentionLabel()) == "Final Reckoning",
            "boss uses its phase two loop");
    Game poolGame;
    require(poolGame.itemData.items.size() >= 40, "data-driven item catalog loaded");
    require(poolGame.eventData.events.size() >= 20, "twenty data-driven events loaded");
    require(poolGame.relicData.relics.size() >= 30, "thirty data-driven relics loaded");
    for (const auto& [id, relic] : poolGame.relicData.relics) {
        require(!relic.name.empty() && !relic.tooltip.empty(), "each relic has a name and tooltip");
        require(poolGame.itemData.get(id).kind == "relic", "each relic has a shop item definition");
    }
    bool hasConditionalEvent = false;
    bool hasEventFight = false;
    bool hasGamble = false;
    for (const EventDefinition& event : poolGame.eventData.events) {
        if (!event.requiresRelic.empty()) hasConditionalEvent = true;
        for (const EventChoice& choice : event.choices) {
            hasEventFight = hasEventFight || choice.fight;
            hasGamble = hasGamble || !choice.gamble.empty();
        }
    }
    require(hasConditionalEvent && hasEventFight && hasGamble, "events include relic gate, event fight, and gamble");
    require(poolGame.itemData.get("cell_Couple").effect == "Couple", "Couple is available as an item");
    require(poolGame.itemData.get("piece_effect_Wordle").effect == "Wordle", "Wordle is available as an item");
    poolGame.grantItem(poolGame.itemData.get("cell_Couple"));
    require(poolGame.ownedEffects.size() == 1, "effect items can be owned for lab use");
    poolGame.addRelic("ruler");
    Board rulerBoard;
    Piece rowPiece;
    rowPiece.id = 8;
    rowPiece.cells = {{0,0},{1,0},{2,0},{3,0}};
    rulerBoard.place(rowPiece, {0,0});
    ScoreResult withoutRuler = calculateScore(rulerBoard);
    ScoreResult withRuler = calculateScore(rulerBoard, nullptr, true, &poolGame.relics, 0, &poolGame.relicData);
    require(withRuler.chips - withoutRuler.chips == 10, "Ruler adds 10 chips for a completed row");
    poolGame.addRelic("corner_office");
    ScoreResult withCorners = calculateScore(rulerBoard, nullptr, true, &poolGame.relics, 0, &poolGame.relicData);
    require(withCorners.chips - withRuler.chips == 6, "Corner Office adds three chips for each covered corner");
    poolGame.addRelic("minimalist");
    ScoreResult minimalist = calculateScore(rulerBoard, nullptr, true, &poolGame.relics, 0, &poolGame.relicData);
    require(minimalist.multiplier == withCorners.multiplier + 2, "Minimalist adds two multiplier with at most two pieces");
    poolGame.addRelic("snowball");
    ScoreResult snowball = calculateScore(rulerBoard, nullptr, true, &poolGame.relics, 2, &poolGame.relicData);
    require(snowball.multiplier == minimalist.multiplier + 3, "Snowball adds one multiplier per fight turn");
    Board mirrorBoard;
    rowPiece.relicBonusChips = 2;
    mirrorBoard.place(rowPiece, {0,0});
    require(calculateScore(mirrorBoard).chips == withoutRuler.chips + 8, "Mirror chip bonuses score per cell");
    Board exactBoard;
    for (int y = 0; y < exactBoard.size; ++y) for (int x = 0; x < exactBoard.size; ++x) {
        Piece cell; cell.id = 100 + y * exactBoard.size + x; cell.cells = {{0,0}}; exactBoard.place(cell, {x,y});
    }
    std::vector<std::string> tightRelic{"tight_fit"};
    ScoreResult fullScore = calculateScore(exactBoard);
    ScoreResult tightScore = calculateScore(exactBoard, nullptr, true, &tightRelic, 0, &poolGame.relicData);
    require(tightScore.multiplier == fullScore.multiplier + 3, "Tight Fit adds three multiplier to a full board");
    poolGame.addRelic("second_wind");
    poolGame.damagePlayer(5000);
    require(poolGame.hp == 1 && poolGame.secondWindUsed, "Second Wind saves lethal damage once");
    poolGame.damagePlayer(1);
    require(poolGame.hp == 0, "Second Wind does not trigger a second time");
    Game spareHand;
    spareHand.addRelic("spare_hand");
    spareHand.replaceDeckForTesting(CLASSIC_DECK);
    require(spareHand.hand.size() == 5, "Spare Hand draws five pieces");
    poolGame.rng.seed(9);
    poolGame.newRun(CLASSIC_DECK);
    for (int i = 0; i < 3; ++i) poolGame.chooseFight();
    require(poolGame.remainingFights[1].easy.size() == 2, "first three normal fights draw from easy pool");
    poolGame.chooseFight();
    require(poolGame.remainingFights[1].hard.size() == 7, "later normal fights draw from hard pool");
    Game acts;
    acts.rng.seed(33);
    acts.newRun(CLASSIC_DECK);
    acts.tileUpgrades.push_back({TileEffect::Buff, {0, 0}});
    acts.advanceAct();
    require(acts.currentAct == 2 && acts.board.size == 5, "second act grows board to five");
    require(acts.tileUpgrades[0].at.x == 0 && acts.tileUpgrades[0].at.y == 0, "tile upgrade position survives board growth");
    acts.advanceAct(); acts.advanceAct();
    require(acts.currentAct == 4 && acts.board.size == 7, "fourth act grows board to seven");

    Game saveSource;
    saveSource.rng.seed(719);
    saveSource.newRun(CLASSIC_DECK);
    saveSource.map.currentNode = 4;
    saveSource.money = 123;
    saveSource.addRelic("ruler");
    saveRun(saveSource, 5);
    Game saveTarget;
    int pendingNode = -1;
    require(loadRun(saveTarget, pendingNode), "Continue loads a saved run");
    require(pendingNode == 5 && saveTarget.map.currentNode == 4, "save restores the entered map node");
    require(saveTarget.money == 123 && saveTarget.hasRelic("ruler"), "save restores run resources and relics");
    require(saveTarget.drawPile.size() == saveSource.drawPile.size() && saveTarget.hand.size() == saveSource.hand.size(),
            "save restores deck and hand sizes");
    require(saveTarget.rng() == saveSource.rng(), "save restores exact RNG state");
    std::remove(RUN_SAVE_PATH);

    std::cout << "All tests passed.\n";
    return 0;
}


