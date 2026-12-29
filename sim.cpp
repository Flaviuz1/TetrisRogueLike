#include "game.cpp"
#include "scoring.cpp"
#include "combat.cpp"
#include <iostream>

constexpr int SIM_RUNS = 100;
constexpr int SIM_ATTACK_PER_TURN = 1;
constexpr int SIM_FIGHT_TURN_LIMIT = 75;

struct FightStats { bool won = false; int turns = 0; int hpLost = 0; };
struct RunStats { bool won = false; int fights = 0; int turns = 0; int hpLost = 0; };

bool placeGreedy(Board& board, Piece& piece) {
    if (piece.cannotPlaceThisTurn) return false;
    int bestScore = -1;
    Piece bestPiece = piece;
    GridPos bestAt{-1, -1};
    for (int flip = 0; flip < 2; ++flip) {
        Piece shape = piece;
        if (flip) shape.flip();
        for (int rotation = 0; rotation < 4; ++rotation) {
            for (int y = 0; y < board.size; ++y) for (int x = 0; x < board.size; ++x) {
                GridPos at{x, y};
                if (!board.canPlace(shape, at)) continue;
                Board trial = board;
                trial.place(shape, at);
                int score = calculateScore(trial, nullptr, true).score;
                if (score > bestScore) { bestScore = score; bestPiece = shape; bestAt = at; }
            }
            shape.rotate();
        }
    }
    if (bestAt.x < 0) return false;
    piece = bestPiece;
    board.place(piece, bestAt);
    return true;
}

FightStats playFight(Game& game, bool boss, const std::vector<std::string>& enemyIds) {
    Combat combat;
    for (const std::string& id : enemyIds) combat.enemies.push_back(game.enemyData.makeEnemy(id, game.rng));
    int startHp = game.hp;
    FightStats stats;
    for (int turn = 0; turn < SIM_FIGHT_TURN_LIMIT && game.hp > 0 && !combat.won(); ++turn) {
        game.board.clearPieces();
        for (Piece& piece : game.hand) placeGreedy(game.board, piece);
        ScoreResult score = calculateScore(game.board, &game.rng, game.effectsEnabled, &game.relics, combat.turn, &game.relicData);
        int incoming = combat.incoming(game.relicValue("warm_cloak"));
        game.damagePlayer(std::max(0, incoming - score.score));
        combat.splitDamage(std::max(0, score.score - incoming));
        stats.turns++;
        if (!combat.won() && game.hp > 0) {
            int hpBefore = game.hp;
            combat.enemyTurn(game.hp, game.board, game.hand, game.rng, game.effectsEnabled, game.relicValue("warm_cloak"));
            if (game.hp < hpBefore && game.hasRelic("emergency_kit") && !game.emergencyKitUsed) {
                game.hp = std::min(HEAL_BASE_HP, game.hp + game.relicValue("emergency_kit"));
                game.emergencyKitUsed = true;
            }
            if (game.hp <= 0 && game.hasRelic("second_wind") && !game.secondWindUsed) { game.hp = 1; game.secondWindUsed = true; }
        }
        int drawLess = combat.drawLessNextTurn;
        combat.drawLessNextTurn = 0;
        game.endTurn(false, drawLess);
    }
    stats.won = combat.won() && game.hp > 0;
    stats.hpLost = std::max(0, startHp - game.hp);
    return stats;
}

RunStats playRun(unsigned int seed) {
    Game game;
    game.rng.seed(seed);
    game.newRun(CLASSIC_DECK);
    RunStats stats;
    int current = -1;
    while (true) {
        MapNode* node = nullptr;
        if (current < 0) {
            for (MapNode& candidate : game.map.nodes) if (candidate.floor == 1) { node = &candidate; break; }
        } else {
            MapNode* previous = game.map.find(current);
            if (!previous || previous->next.empty()) break;
            int selected = previous->next.front();
            // Greedy route favors labs, then rests, then fights and events.
            for (int id : previous->next) {
                MapNode* candidate = game.map.find(id);
                if (candidate && (candidate->type == MapNodeType::Lab || candidate->type == MapNodeType::Rest)) { selected = id; break; }
            }
            node = game.map.find(selected);
        }
        if (!node) break;
        current = node->id;
        if (node->type == MapNodeType::Fight || node->type == MapNodeType::Elite || node->type == MapNodeType::Boss) {
            game.startFight();
            bool boss = node->type == MapNodeType::Boss;
            bool elite = node->type == MapNodeType::Elite;
            std::vector<std::string> ids = game.chooseFight(boss, elite);
            FightStats fight = playFight(game, boss, ids);
            ++stats.fights;
            stats.turns += fight.turns;
            stats.hpLost += fight.hpLost;
            if (!fight.won) return stats;
            if (node->type == MapNodeType::Fight) game.money += 25;
            else if (elite) {
                std::string relic = game.randomRelicId();
                if (!relic.empty()) game.addRelic(relic);
            }
            else if (game.currentAct == MAX_ACTS) { stats.won = true; return stats; }
            else { game.advanceAct(); current = -1; }
        } else if (node->type == MapNodeType::Rest) {
            game.hp = std::min(HEAL_BASE_HP, game.hp + HEAL_BASE_HP * HEAL_PERCENT / 100);
        } else if (node->type == MapNodeType::Event) {
            // Bot takes the small guaranteed heal option.
            game.hp = std::min(HEAL_BASE_HP, game.hp + HEAL_BASE_HP / 20);
        } else if (node->type == MapNodeType::Shop) {
            // The bot skips when it has no data-backed purchase options.
        }
    }
    return stats;
}

int main() {
    int wins = 0, totalFights = 0, totalTurns = 0, totalHpLost = 0;
    for (int run = 0; run < SIM_RUNS; ++run) {
        RunStats stats = playRun(static_cast<unsigned int>(run));
        wins += stats.won;
        totalFights += stats.fights;
        totalTurns += stats.turns;
        totalHpLost += stats.hpLost;
    }
    double winRate = 100.0 * wins / SIM_RUNS;
    double turnsPerFight = totalFights ? static_cast<double>(totalTurns) / totalFights : 0.0;
    double hpLostPerAct = static_cast<double>(totalHpLost) / SIM_RUNS;
    std::cout << "runs=" << SIM_RUNS << " win_rate=" << winRate << "%"
              << " turns_per_fight=" << turnsPerFight
              << " hp_lost_per_act=" << hpLostPerAct << '\n';
    return 0;
}
