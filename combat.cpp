#pragma once
#include <algorithm>
#include <random>
#include <string>
#include <map>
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
constexpr int NEGATIVE_TILE_EFFECT_VARIANTS = 4;
constexpr int BOSS_PHASE_TWO_PERCENT = 50;

enum class StatusType {
    Enraged, Block, Piercing, Tricky, Vulnerable, Weak, Sponge,
    Sleep, Charmed, Traitor
};

enum class EnemyMoveType { Attack, Heal, Block, LovingMother, WhateverItTakes, NotHere, NotThat, MaybeNextTime };

enum class EnemyEffectType {
    Attack, Heal, Block, Buff, DrawLess, NoRotate, DebuffSquares,
    MassiveDebuffSquares, CancelSquares, ThornsSquares, Summon,
    Enraged, Tricky, NotHere, NotThat, MaybeNextTime, WhateverItTakes,
    Sleep, Charmed, Traitor, Cleanse
};

struct EnemyEffect {
    EnemyEffectType type = EnemyEffectType::Attack;
    int amount = 0;
    std::string target = "self";
    std::string name;
    int hp = DEFAULT_SUMMON_HP;
    int damage = DEFAULT_SUMMON_DAMAGE;
};

struct EnemyMove {
    EnemyMoveType type = EnemyMoveType::Attack;
    int amount = 0;
    bool all = false;
    std::string allyName;
    int allyHp = DEFAULT_SUMMON_HP;
    int allyDamage = DEFAULT_SUMMON_DAMAGE;
    std::string name;
    std::vector<EnemyEffect> effects;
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
    int attackBuff = 0;
    bool boss = false;
    std::vector<Status> statuses;
    std::vector<EnemyMove> moves;
    std::vector<EnemyMove> phaseTwoMoves;
    bool phaseTwoActive = false;
    size_t moveIndex = 0;

    const std::vector<EnemyMove>& activeMoves() const {
        return phaseTwoActive && !phaseTwoMoves.empty() ? phaseTwoMoves : moves;
    }

    int amount(StatusType type) const {
        for (const Status& status : statuses) if (status.type == type) return status.amount;
        return 0;
    }
    bool has(StatusType type) const { return amount(type) > 0; }
    int scaleAttack(int base) const {
        int hit = base + attackBuff;
        if (has(StatusType::Weak)) hit = (hit * (STATUS_PERCENT_BASE - STATUS_WEAK_PERCENT) + STATUS_ROUNDING_BIAS) / STATUS_PERCENT_BASE;
        if (int rage = amount(StatusType::Enraged); rage > 0)
            hit = (hit * (STATUS_PERCENT_BASE + STATUS_ENRAGED_STEP_PERCENT * rage) + STATUS_ROUNDING_BIAS) / STATUS_PERCENT_BASE;
        return hit;
    }
    int nextAttackDamage() const { return scaleAttack(damage); }
    int nextMoveAmount() const {
        const auto& active = activeMoves();
        if (active.empty()) return nextAttackDamage();
        const EnemyMove& move = active[moveIndex % active.size()];
        if (!move.effects.empty()) {
            int amount = 0;
            for (const EnemyEffect& effect : move.effects)
                if (effect.type == EnemyEffectType::Attack) amount += scaleAttack(effect.amount);
                else amount += effect.amount;
            return amount;
        }
        return move.type == EnemyMoveType::Attack ? nextAttackDamage() : move.amount;
    }
    const char* intentionLabel() const {
        if (has(StatusType::Tricky)) return "???";
        const auto& active = activeMoves();
        if (active.empty()) return "Attack";
        if (!active[moveIndex % active.size()].name.empty()) return active[moveIndex % active.size()].name.c_str();
        switch (active[moveIndex % active.size()].type) {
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
    int drawLessNextTurn = 0;
    bool noRotateNextTurn = false;

    void startFight1() {
        enemies = {{"Enemy 1", 200, 200, 80}, {"Enemy 2", 200, 200, 80}};
        enemies[0].moves = {{EnemyMoveType::Attack}};
        enemies[1].moves = {{EnemyMoveType::WhateverItTakes}, {EnemyMoveType::Attack}};
        turn = 0;
        notThatNextTurn = false;
        drawLessNextTurn = 0;
        noRotateNextTurn = false;
    }
    void startBossFight() {
        enemies = {{"Boss", 1200, 1200, 300, true}};
        enemies[0].moves = {{EnemyMoveType::MaybeNextTime}, {EnemyMoveType::WhateverItTakes}, {EnemyMoveType::Attack}};
        turn = 0;
        notThatNextTurn = false;
        drawLessNextTurn = 0;
        noRotateNextTurn = false;
    }
    int incoming(int attackReduction = 0) const {
        int total = 0;
        for (const Enemy& enemy : enemies) {
            if (enemy.hp <= 0 || enemy.has(StatusType::Sleep) || enemy.has(StatusType::Charmed) || enemy.has(StatusType::Piercing)) continue;
            const auto& activeMoves = enemy.activeMoves();
            if (!activeMoves.empty()) {
                const EnemyMove& move = activeMoves[enemy.moveIndex % activeMoves.size()];
                if (!move.effects.empty()) {
                    int hit = 0;
                    for (const EnemyEffect& effect : move.effects)
                        if (effect.type == EnemyEffectType::Attack) hit += enemy.scaleAttack(effect.amount);
                    total += std::max(0, hit - attackReduction);
                    continue;
                }
                if (move.type != EnemyMoveType::Attack) continue;
            }
            int hit = enemy.damage;
            if (enemy.has(StatusType::Weak)) hit = (hit * (STATUS_PERCENT_BASE - STATUS_WEAK_PERCENT) + STATUS_ROUNDING_BIAS) / STATUS_PERCENT_BASE;
            if (int rage = enemy.amount(StatusType::Enraged); rage > 0) hit = (hit * (STATUS_PERCENT_BASE + STATUS_ENRAGED_STEP_PERCENT * rage) + STATUS_ROUNDING_BIAS) / STATUS_PERCENT_BASE;
            total += std::max(0, hit - attackReduction);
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
        if (enemy.boss && !enemy.phaseTwoActive && !enemy.phaseTwoMoves.empty() &&
            enemy.hp * 100 < enemy.maxHp * BOSS_PHASE_TWO_PERCENT) {
            enemy.phaseTwoActive = true;
            enemy.moveIndex = 0;
        }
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
    void applyDataEffect(const EnemyEffect& effect, int source, int& playerHp, Board& board,
                        std::mt19937& rng, bool& effectsEnabled) {
        auto targets = [&]() {
            std::vector<int> result;
            if (effect.target == "all") {
                for (int i = 0; i < static_cast<int>(enemies.size()); ++i)
                    if (enemies[i].hp > 0) result.push_back(i);
            } else if (source >= 0 && source < static_cast<int>(enemies.size()) && enemies[source].hp > 0) {
                result.push_back(source);
            }
            return result;
        };
        switch (effect.type) {
        case EnemyEffectType::Attack: break; // counted before the enemy turn
        case EnemyEffectType::Heal:
            for (int i : targets()) {
                if (enemies[i].has(StatusType::Sponge)) continue;
                int amount = (enemies[i].maxHp * effect.amount + STATUS_ROUNDING_BIAS) / STATUS_PERCENT_BASE;
                enemies[i].hp = std::min(enemies[i].maxHp, enemies[i].hp + amount);
            }
            break;
        case EnemyEffectType::Block:
            for (int i : targets()) enemies[i].apply(StatusType::Block, effect.amount);
            break;
        case EnemyEffectType::Buff:
            for (int i : targets()) enemies[i].attackBuff += effect.amount;
            break;
        case EnemyEffectType::DrawLess: drawLessNextTurn += effect.amount; break;
        case EnemyEffectType::NoRotate: noRotateNextTurn = true; break;
        case EnemyEffectType::DebuffSquares:
        case EnemyEffectType::MassiveDebuffSquares:
        case EnemyEffectType::CancelSquares:
        case EnemyEffectType::ThornsSquares: {
            TileEffect tile = effect.type == EnemyEffectType::MassiveDebuffSquares ? TileEffect::MassiveDebuff :
                effect.type == EnemyEffectType::CancelSquares ? TileEffect::Cancel :
                effect.type == EnemyEffectType::ThornsSquares ? TileEffect::Thorns : TileEffect::Debuff;
            std::vector<GridPos> candidates;
            for (int y = 0; y < board.size; ++y) for (int x = 0; x < board.size; ++x)
                if (board.grid[y][x].tileEffect == TileEffect::None) candidates.push_back({x, y});
            for (int count = 0; count < effect.amount && !candidates.empty(); ++count) {
                std::uniform_int_distribution<int> pick(0, static_cast<int>(candidates.size()) - 1);
                int index = pick(rng);
                if (effect.type == EnemyEffectType::DebuffSquares) {
                    std::uniform_int_distribution<int> kind(0, NEGATIVE_TILE_EFFECT_VARIANTS - 1);
                    switch (kind(rng)) {
                    case 0: tile = TileEffect::Debuff; break;
                    case 1: tile = TileEffect::MassiveDebuff; break;
                    case 2: tile = TileEffect::Cancel; break;
                    default: tile = TileEffect::Thorns; break;
                    }
                }
                board.setTileEffect(candidates[index], tile, true);
                candidates.erase(candidates.begin() + index);
            }
            break;
        }
        case EnemyEffectType::Summon: {
            int alive = 0, deadSlot = -1;
            for (int i = 0; i < static_cast<int>(enemies.size()); ++i) {
                if (enemies[i].hp > 0) ++alive;
                else if (deadSlot < 0) deadSlot = i;
            }
            if (alive < SUMMON_LIMIT) {
                Enemy summoned{effect.name, effect.hp, effect.hp, effect.damage};
                if (deadSlot >= 0) enemies[deadSlot] = std::move(summoned);
                else enemies.push_back(std::move(summoned));
            }
            break;
        }
        case EnemyEffectType::Enraged:
            for (int i : targets()) enemies[i].apply(StatusType::Enraged, effect.amount);
            break;
        case EnemyEffectType::Tricky:
            for (int i : targets()) enemies[i].apply(StatusType::Tricky);
            break;
        case EnemyEffectType::NotHere: {
            std::vector<GridPos> candidates;
            for (int y = 0; y < board.size; ++y) for (int x = 0; x < board.size; ++x)
                if (board.grid[y][x].tileEffect == TileEffect::None) candidates.push_back({x, y});
            if (!candidates.empty()) {
                std::uniform_int_distribution<int> pick(0, static_cast<int>(candidates.size()) - 1);
                board.setTileEffect(candidates[pick(rng)], TileEffect::Block, true);
            }
            break;
        }
        case EnemyEffectType::NotThat: notThatNextTurn = true; break;
        case EnemyEffectType::MaybeNextTime: effectsEnabled = false; break;
        case EnemyEffectType::WhateverItTakes:
            if (source >= 0 && source < static_cast<int>(enemies.size())) {
                enemies[source].apply(StatusType::Vulnerable, WHATEVER_STATUS_AMOUNT, true);
                enemies[source].apply(StatusType::Weak, WHATEVER_STATUS_AMOUNT, true);
                enemies[source].apply(StatusType::Piercing, WHATEVER_STATUS_AMOUNT, true);
            }
            break;
        case EnemyEffectType::Sleep:
            for (int i : targets()) enemies[i].apply(StatusType::Sleep, effect.amount);
            break;
        case EnemyEffectType::Charmed:
            for (int i : targets()) enemies[i].apply(StatusType::Charmed, effect.amount);
            break;
        case EnemyEffectType::Traitor:
            for (int i : targets()) enemies[i].apply(StatusType::Traitor, effect.amount);
            break;
        case EnemyEffectType::Cleanse:
            for (int i : targets()) enemies[i].cleanseBuffs();
            break;
        }
    }
    void enemyTurn(int& playerHp, Board& board, std::vector<Piece>& hand, std::mt19937& rng, bool& effectsEnabled, int attackReduction = 0) {
        for (int i = 0; i < static_cast<int>(enemies.size()); ++i) {
            Enemy& enemy = enemies[i];
            if (enemy.hp <= 0) continue;
            if (enemy.has(StatusType::Sleep)) {
                enemy.remove(StatusType::Sleep);
                continue;
            }
            EnemyMove move;
            const auto& activeMoves = enemy.activeMoves();
            if (!activeMoves.empty()) {
                move = activeMoves[enemy.moveIndex % activeMoves.size()];
                ++enemy.moveIndex;
            }
            if (!move.effects.empty()) {
                bool wasCharmed = enemy.has(StatusType::Charmed);
                if (wasCharmed) {
                    enemy.remove(StatusType::Charmed);
                    enemy.remove(StatusType::Tricky);
                    for (const EnemyEffect& effect : move.effects) {
                        if (effect.type == EnemyEffectType::Attack) {
                            int hit = enemy.scaleAttack(effect.amount);
                            int alive = 0;
                            for (int j = 0; j < static_cast<int>(enemies.size()); ++j)
                                if (j != i && enemies[j].hp > 0) ++alive;
                            if (alive == 0) damageEnemy(i, hit);
                            else {
                                int share = (hit + alive - 1) / alive;
                                for (int j = 0; j < static_cast<int>(enemies.size()); ++j)
                                    if (j != i && enemies[j].hp > 0) damageEnemy(j, share);
                            }
                        } else if (effect.type == EnemyEffectType::Heal) {
                            int amount = (MOVE_HEAL_PLAYER_MAX_HP * effect.amount + STATUS_ROUNDING_BIAS) / STATUS_PERCENT_BASE;
                            playerHp = std::min(MOVE_HEAL_PLAYER_MAX_HP, playerHp + amount);
                        }
                    }
                } else {
                    bool piercingUsed = false;
                    for (const EnemyEffect& effect : move.effects) {
                        if (effect.type == EnemyEffectType::Attack && enemy.has(StatusType::Piercing) && !piercingUsed) {
                            playerHp -= std::max(0, enemy.scaleAttack(effect.amount) - attackReduction);
                            enemy.remove(StatusType::Piercing);
                            piercingUsed = true;
                        } else applyDataEffect(effect, i, playerHp, board, rng, effectsEnabled);
                    }
                    enemy.remove(StatusType::Tricky);
                }
                continue;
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
                if (!others) damageEnemy(i, hit);
                else {
                    int each = (hit + others - 1) / others;
                    for (int j = 0; j < static_cast<int>(enemies.size()); ++j)
                        if (j != i && enemies[j].hp > 0) damageEnemy(j, each);
                }
                enemy.remove(StatusType::Charmed);
            } else if (move.type == EnemyMoveType::Attack && enemy.has(StatusType::Piercing)) {
                playerHp -= std::max(0, hit - attackReduction);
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
