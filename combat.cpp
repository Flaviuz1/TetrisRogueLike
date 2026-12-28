#pragma once
#include <algorithm>
#include <random>
#include <string>
#include <vector>

constexpr int STATUS_VULNERABLE_PERCENT = 50;
constexpr int STATUS_WEAK_PERCENT = 50;
constexpr int STATUS_ENRAGED_STEP_PERCENT = 50;
constexpr int STATUS_TICK_AMOUNT = 1;
constexpr int CRIPPLING_DOOM_TURN = 75;
constexpr int MOVE_HEAL_PLAYER_MAX_HP = 1000;
constexpr int SUMMON_LIMIT = 3;
constexpr int DEFAULT_SUMMON_HP = 100;
constexpr int DEFAULT_SUMMON_DAMAGE = 30;
constexpr int STATUS_PERCENT_BASE = 100;
constexpr int STATUS_ROUNDING_BIAS = 50;
constexpr int WHATEVER_STATUS_AMOUNT = 1;

enum class StatusType {
    Enraged, Block, Piercing, Tricky, Vulnerable, Weak, Sponge,
    Sleep, Charmed, Traitor
};

enum class EnemyMoveType { Attack, Heal, Block, LovingMother, WhateverItTakes, NotHere, NotThat, MaybeNextTime };

struct EnemyMove {
    EnemyMoveType type = EnemyMoveType::Attack;
    int amount = 0;
    bool all = false;
    std::string allyName;
    int allyHp = DEFAULT_SUMMON_HP;
    int allyDamage = DEFAULT_SUMMON_DAMAGE;
};

struct Status {
    StatusType type;
    int amount = 1;
    bool skipNextTick = false;

    bool ticksDown() const {
        return type == StatusType::Vulnerable || type == StatusType::Weak || type == StatusType::Sponge;
    }
    bool isOnOff() const {
        return type == StatusType::Piercing || type == StatusType::Tricky ||
               type == StatusType::Sleep || type == StatusType::Charmed || type == StatusType::Traitor;
    }
    const char* label() const {
        switch (type) {
        case StatusType::Enraged: return "Rage";
        case StatusType::Block: return "Block";
        case StatusType::Piercing: return "Pierce";
        case StatusType::Tricky: return "Tricky";
        case StatusType::Vulnerable: return "Vuln";
        case StatusType::Weak: return "Weak";
        case StatusType::Sponge: return "Sponge";
        case StatusType::Sleep: return "Sleep";
        case StatusType::Charmed: return "Charm";
        case StatusType::Traitor: return "Traitor";
        }
        return "?";
    }
};

struct Enemy {
    std::string name;
    int hp = 0;
    int maxHp = 0;
    int damage = 0;
    bool boss = false;
    std::vector<Status> statuses;
    std::vector<EnemyMove> moves;
    size_t moveIndex = 0;

    int amount(StatusType type) const {
        for (const Status& status : statuses) if (status.type == type) return status.amount;
        return 0;
    }
    bool has(StatusType type) const { return amount(type) > 0; }
    int nextAttackDamage() const {
        int hit = damage;
        if (has(StatusType::Weak)) hit = (hit * (STATUS_PERCENT_BASE - STATUS_WEAK_PERCENT) + STATUS_ROUNDING_BIAS) / STATUS_PERCENT_BASE;
        if (int rage = amount(StatusType::Enraged); rage > 0)
            hit = (hit * (STATUS_PERCENT_BASE + STATUS_ENRAGED_STEP_PERCENT * rage) + STATUS_ROUNDING_BIAS) / STATUS_PERCENT_BASE;
        return hit;
    }
    int nextMoveAmount() const {
        if (moves.empty()) return nextAttackDamage();
        const EnemyMove& move = moves[moveIndex % moves.size()];
        return move.type == EnemyMoveType::Attack ? nextAttackDamage() : move.amount;
    }
    const char* intentionLabel() const {
        if (has(StatusType::Tricky)) return "???";
        if (moves.empty()) return "Attack";
        switch (moves[moveIndex % moves.size()].type) {
        case EnemyMoveType::Attack: return "Attack";
        case EnemyMoveType::Heal: return "Heal";
        case EnemyMoveType::Block: return "Block";
        case EnemyMoveType::LovingMother: return "Loving Mother";
        case EnemyMoveType::WhateverItTakes: return "Whatever It Takes";
        case EnemyMoveType::NotHere: return "Not Here";
        case EnemyMoveType::NotThat: return "Not That";
        case EnemyMoveType::MaybeNextTime: return "Maybe Next Time";
        }
        return "?";
    }
    void apply(StatusType type, int value = 1, bool appliedDuringEnemyTurn = false) {
        if (value <= 0 || has(StatusType::Sponge)) return;
        if (boss && (type == StatusType::Sleep || type == StatusType::Charmed)) return;
        auto it = std::find_if(statuses.begin(), statuses.end(), [type](const Status& s) { return s.type == type; });
        if (it == statuses.end()) statuses.push_back({type, value, appliedDuringEnemyTurn});
        else if (!it->isOnOff()) { it->amount += value; it->skipNextTick = it->skipNextTick || appliedDuringEnemyTurn; }
    }
    void remove(StatusType type) {
        std::erase_if(statuses, [type](const Status& status) { return status.type == type; });
    }
    void cleanseBuffs() {
        remove(StatusType::Enraged);
        remove(StatusType::Block);
        remove(StatusType::Piercing);
        remove(StatusType::Tricky);
        remove(StatusType::Traitor);
    }
    void tickStatuses() {
        for (Status& status : statuses) {
            if (status.skipNextTick) { status.skipNextTick = false; continue; }
            if (status.ticksDown()) status.amount = std::max(0, status.amount - STATUS_TICK_AMOUNT);
        }
        std::erase_if(statuses, [](const Status& status) { return status.amount <= 0; });
    }
};

struct Combat {
    std::vector<Enemy> enemies;
    int turn = 0;
    bool notThatNextTurn = false;

    void startFight1() {
        enemies = {{"Enemy 1", 200, 200, 80}, {"Enemy 2", 200, 200, 80}};
        enemies[0].moves = {{EnemyMoveType::Attack}};
        enemies[1].moves = {{EnemyMoveType::WhateverItTakes}, {EnemyMoveType::Attack}};
        turn = 0;
        notThatNextTurn = false;
    }
    void startBossFight() {
        enemies = {{"Boss", 1200, 1200, 300, true}};
        enemies[0].moves = {{EnemyMoveType::MaybeNextTime}, {EnemyMoveType::WhateverItTakes}, {EnemyMoveType::Attack}};
        turn = 0;
        notThatNextTurn = false;
    }
    int incoming() const {
        int total = 0;
        for (const Enemy& enemy : enemies) {
            if (enemy.hp <= 0 || enemy.has(StatusType::Sleep) || enemy.has(StatusType::Charmed) || enemy.has(StatusType::Piercing)) continue;
            if (!enemy.moves.empty() && enemy.moves[enemy.moveIndex % enemy.moves.size()].type != EnemyMoveType::Attack) continue;
            int hit = enemy.damage;
            if (enemy.has(StatusType::Weak)) hit = (hit * (STATUS_PERCENT_BASE - STATUS_WEAK_PERCENT) + STATUS_ROUNDING_BIAS) / STATUS_PERCENT_BASE;
            if (int rage = enemy.amount(StatusType::Enraged); rage > 0) hit = (hit * (STATUS_PERCENT_BASE + STATUS_ENRAGED_STEP_PERCENT * rage) + STATUS_ROUNDING_BIAS) / STATUS_PERCENT_BASE;
            total += hit;
        }
        return total;
    }
    bool won() const {
        return std::none_of(enemies.begin(), enemies.end(), [](const Enemy& enemy) { return enemy.hp > 0; });
    }
    void addStatus(int target, StatusType type, int value = 1) {
        if (target >= 0 && target < static_cast<int>(enemies.size()) && enemies[target].hp > 0)
            enemies[target].apply(type, value);
    }
    void cleanse(int target) {
        if (target >= 0 && target < static_cast<int>(enemies.size())) enemies[target].cleanseBuffs();
    }
    void damageEnemy(int target, int damage) {
        if (damage <= 0 || target < 0 || target >= static_cast<int>(enemies.size())) return;
        Enemy& enemy = enemies[target];
        if (enemy.hp <= 0) return;
        int dealt = damage;
        if (enemy.has(StatusType::Vulnerable)) dealt = (dealt * (STATUS_PERCENT_BASE + STATUS_VULNERABLE_PERCENT) + STATUS_ROUNDING_BIAS) / STATUS_PERCENT_BASE;
        int absorbed = std::min(enemy.amount(StatusType::Block), dealt);
        dealt -= absorbed;
        int hpDamage = std::min(enemy.hp, dealt);
        enemy.hp -= hpDamage;
        enemy.remove(StatusType::Block); // Block lasts until the player's next attack.
        int overkill = std::max(0, dealt - hpDamage);
        if (enemy.hp == 0 && enemy.has(StatusType::Traitor) && overkill > 0) {
            int alive = 0;
            for (int i = 0; i < static_cast<int>(enemies.size()); ++i) if (i != target && enemies[i].hp > 0) ++alive;
            if (alive > 0) {
                int spread = overkill * 2;
                int share = spread / alive;
                int remainder = spread % alive;
                for (int i = 0; i < static_cast<int>(enemies.size()); ++i) {
                    if (i == target || enemies[i].hp <= 0) continue;
                    int amount = share + (remainder > 0 ? 1 : 0);
                    if (remainder > 0) --remainder;
                    damageEnemy(i, amount);
                }
            }
        }
    }
    void splitDamage(int damage) {
        int alive = 0;
        for (const Enemy& enemy : enemies) if (enemy.hp > 0) ++alive;
        if (damage <= 0 || alive == 0) return;
        int share = damage / alive;
        int remainder = damage % alive;
        for (int i = 0; i < static_cast<int>(enemies.size()); ++i) {
            if (enemies[i].hp <= 0) continue;
            int amount = share + (remainder > 0 ? 1 : 0);
            if (remainder > 0) --remainder;
            damageEnemy(i, amount);
        }
    }
    void enemyTurn(int& playerHp, Board& board, std::vector<Piece>& hand, std::mt19937& rng, bool& effectsEnabled) {
        for (int i = 0; i < static_cast<int>(enemies.size()); ++i) {
            Enemy& enemy = enemies[i];
            if (enemy.hp <= 0) continue;
            if (enemy.has(StatusType::Sleep)) {
                enemy.remove(StatusType::Sleep);
                continue;
            }
            EnemyMove move;
            if (!enemy.moves.empty()) {
                move = enemy.moves[enemy.moveIndex % enemy.moves.size()];
                ++enemy.moveIndex;
            }
            int hit = enemy.damage;
            if (enemy.has(StatusType::Weak)) hit = (hit * (STATUS_PERCENT_BASE - STATUS_WEAK_PERCENT) + STATUS_ROUNDING_BIAS) / STATUS_PERCENT_BASE;
            if (int rage = enemy.amount(StatusType::Enraged); rage > 0) hit = (hit * (STATUS_PERCENT_BASE + STATUS_ENRAGED_STEP_PERCENT * rage) + STATUS_ROUNDING_BIAS) / STATUS_PERCENT_BASE;
            // Charm consumes the move regardless of its type. Only attacks and
            // heals have a redirected result; other moves simply fizzle.
            if (enemy.has(StatusType::Charmed)) {
                enemy.remove(StatusType::Charmed);
                enemy.remove(StatusType::Tricky);
                if (move.type == EnemyMoveType::Attack) {
                    int others = 0;
                    for (int j = 0; j < static_cast<int>(enemies.size()); ++j)
                        if (j != i && enemies[j].hp > 0) ++others;
                    if (others == 0) playerHp -= hit;
                    else {
                        int each = (hit + others - 1) / others;
                        for (int j = 0; j < static_cast<int>(enemies.size()); ++j)
                            if (j != i && enemies[j].hp > 0) damageEnemy(j, each);
                    }
                } else if (move.type == EnemyMoveType::Heal) {
                    int amount = (MOVE_HEAL_PLAYER_MAX_HP * move.amount + STATUS_ROUNDING_BIAS) / STATUS_PERCENT_BASE;
                    playerHp = std::min(MOVE_HEAL_PLAYER_MAX_HP, playerHp + amount);
                }
                continue;
            }
            if (move.type == EnemyMoveType::Attack && enemy.has(StatusType::Charmed)) {
                int others = 0;
                for (const Enemy& other : enemies) if (other.hp > 0 && &other != &enemy) ++others;
                if (!others) playerHp -= hit;
                else {
                    int each = (hit + others - 1) / others;
                    for (int j = 0; j < static_cast<int>(enemies.size()); ++j)
                        if (j != i && enemies[j].hp > 0) damageEnemy(j, each);
                }
                enemy.remove(StatusType::Charmed);
            } else if (move.type == EnemyMoveType::Attack && enemy.has(StatusType::Piercing)) {
                playerHp -= hit;
                enemy.remove(StatusType::Piercing);
            }
            enemy.remove(StatusType::Tricky);
            switch (move.type) {
            case EnemyMoveType::Attack: break; // resolved by the combined incoming attack
            case EnemyMoveType::Heal: {
                if (enemy.has(StatusType::Charmed)) {
                    int amount = (MOVE_HEAL_PLAYER_MAX_HP * move.amount + STATUS_ROUNDING_BIAS) / STATUS_PERCENT_BASE;
                    playerHp = std::min(MOVE_HEAL_PLAYER_MAX_HP, playerHp + amount);
                    enemy.remove(StatusType::Charmed);
                }
                else if (move.all) {
                    for (Enemy& target : enemies)
                        if (target.hp > 0 && !target.has(StatusType::Sponge)) {
                            int amount = (target.maxHp * move.amount + STATUS_ROUNDING_BIAS) / STATUS_PERCENT_BASE;
                            target.hp = std::min(target.maxHp, target.hp + amount);
                        }
                } else {
                    int targetIndex = (i + 1) % static_cast<int>(enemies.size());
                    if (enemies[targetIndex].hp > 0 && !enemies[targetIndex].has(StatusType::Sponge)) {
                        int amount = (enemies[targetIndex].maxHp * move.amount + STATUS_ROUNDING_BIAS) / STATUS_PERCENT_BASE;
                        enemies[targetIndex].hp = std::min(enemies[targetIndex].maxHp, enemies[targetIndex].hp + amount);
                    }
                }
                break;
            }
            case EnemyMoveType::Block:
                for (int j = 0; j < static_cast<int>(enemies.size()); ++j) {
                    Enemy& target = enemies[j];
                    if (target.hp <= 0 || target.has(StatusType::Sponge) || (!move.all && j != i)) continue;
                    target.apply(StatusType::Block, move.amount);
                }
                break;
            case EnemyMoveType::LovingMother: {
                int alive = 0;
                int deadSlot = -1;
                for (int j = 0; j < static_cast<int>(enemies.size()); ++j) {
                    if (enemies[j].hp > 0) ++alive;
                    else if (deadSlot < 0) deadSlot = j;
                }
                if (alive < SUMMON_LIMIT) {
                    Enemy summoned{move.allyName, move.allyHp, move.allyHp, move.allyDamage};
                    if (deadSlot >= 0) enemies[deadSlot] = std::move(summoned);
                    else enemies.push_back(std::move(summoned));
                }
                break;
            }
            case EnemyMoveType::WhateverItTakes:
                enemy.apply(StatusType::Vulnerable, WHATEVER_STATUS_AMOUNT, true);
                enemy.apply(StatusType::Weak, WHATEVER_STATUS_AMOUNT, true);
                enemy.apply(StatusType::Piercing, WHATEVER_STATUS_AMOUNT, true);
                break;
            case EnemyMoveType::NotHere: {
                std::vector<GridPos> candidates;
                for (int y = 0; y < board.size; ++y) for (int x = 0; x < board.size; ++x)
                    if (board.grid[y][x].tileEffect == TileEffect::None) candidates.push_back({x, y});
                if (!candidates.empty()) {
                    std::uniform_int_distribution<int> pick(0, static_cast<int>(candidates.size()) - 1);
                    GridPos at = candidates[pick(rng)];
                    board.setTileEffect(at, TileEffect::Block, true);
                }
                break;
            }
            case EnemyMoveType::NotThat: notThatNextTurn = true; break;
            case EnemyMoveType::MaybeNextTime: effectsEnabled = false; break;
            }
        }
        ++turn;
        for (Enemy& enemy : enemies) enemy.tickStatuses();
    }
};
