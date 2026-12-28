#include "board.cpp"
#include "combat.cpp"
#include "scoring.cpp"
#include <cstdlib>
#include <iostream>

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

    std::cout << "All smoke tests passed.\n";
    return 0;
}


