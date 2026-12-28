#pragma once
#include "combat.cpp"
#include "json.hpp"
#include <fstream>
#include <set>
#include <stdexcept>

using nlohmann::json;

struct EnemyDefinition {
    std::string id;
    int hp = 0;
    bool boss = false;
    std::vector<int> start;
    std::vector<EnemyMove> moves;
    std::vector<EnemyMove> phaseTwoMoves;
};

struct EnemyFightPools {
    using Fight = std::vector<std::string>;
    std::vector<Fight> easy;
    std::vector<Fight> hard;
    std::vector<Fight> elite;
    std::vector<Fight> boss;
};

inline EnemyEffectType enemyEffectType(const std::string& value) {
    static const std::map<std::string, EnemyEffectType> types = {
        {"attack", EnemyEffectType::Attack}, {"heal", EnemyEffectType::Heal},
        {"block", EnemyEffectType::Block}, {"buff", EnemyEffectType::Buff},
        {"draw_less", EnemyEffectType::DrawLess}, {"no_rotate", EnemyEffectType::NoRotate},
        {"debuff_squares", EnemyEffectType::DebuffSquares},
        {"massive_debuff_squares", EnemyEffectType::MassiveDebuffSquares},
        {"cancel_squares", EnemyEffectType::CancelSquares}, {"thorns_squares", EnemyEffectType::ThornsSquares},
        {"summon", EnemyEffectType::Summon}, {"enraged", EnemyEffectType::Enraged},
        {"loving_mother", EnemyEffectType::Summon},
        {"tricky", EnemyEffectType::Tricky}, {"not_here", EnemyEffectType::NotHere},
        {"not_that", EnemyEffectType::NotThat}, {"maybe_next_time", EnemyEffectType::MaybeNextTime},
        {"whatever_it_takes", EnemyEffectType::WhateverItTakes}, {"sleep", EnemyEffectType::Sleep},
        {"charmed", EnemyEffectType::Charmed}, {"traitor", EnemyEffectType::Traitor},
        {"cleanse", EnemyEffectType::Cleanse}
    };
    auto found = types.find(value);
    if (found == types.end()) throw std::runtime_error("Unknown enemy effect type: " + value);
    return found->second;
}

inline EnemyMoveType legacyMoveType(EnemyEffectType type) {
    switch (type) {
    case EnemyEffectType::Attack: return EnemyMoveType::Attack;
    case EnemyEffectType::Heal: return EnemyMoveType::Heal;
    case EnemyEffectType::Block: return EnemyMoveType::Block;
    case EnemyEffectType::Summon: return EnemyMoveType::LovingMother;
    case EnemyEffectType::WhateverItTakes: return EnemyMoveType::WhateverItTakes;
    case EnemyEffectType::NotHere: return EnemyMoveType::NotHere;
    case EnemyEffectType::NotThat: return EnemyMoveType::NotThat;
    case EnemyEffectType::MaybeNextTime: return EnemyMoveType::MaybeNextTime;
    default: return EnemyMoveType::Attack;
    }
}

struct EnemyData {
    std::map<std::string, EnemyDefinition> enemies;
    std::map<int, EnemyFightPools> fights;

    static EnemyEffect readEffect(const json& value) {
        EnemyEffect effect;
        effect.type = enemyEffectType(value.at("type").get<std::string>());
        effect.amount = value.value("amount", 0);
        effect.target = value.value("target", std::string("self"));
        if (effect.target != "self" && effect.target != "all")
            throw std::runtime_error("Unknown enemy effect target: " + effect.target);
        effect.name = value.value("name", std::string{});
        effect.hp = value.value("hp", DEFAULT_SUMMON_HP);
        effect.damage = value.value("damage", DEFAULT_SUMMON_DAMAGE);
        return effect;
    }
    static EnemyMove readMove(const json& value) {
        EnemyMove move;
        move.name = value.at("name").get<std::string>();
        const auto& effects = value.at("effects");
        if (!effects.is_array() || effects.empty()) throw std::runtime_error("Enemy move '" + move.name + "' needs effects");
        for (const json& item : effects) move.effects.push_back(readEffect(item));
        move.type = legacyMoveType(move.effects.front().type);
        move.amount = move.effects.front().amount;
        move.all = move.effects.front().target == "all";
        move.allyName = move.effects.front().name;
        move.allyHp = move.effects.front().hp;
        move.allyDamage = move.effects.front().damage;
        return move;
    }
    static std::vector<EnemyMove> readMoves(const json& value, const std::string& id) {
        if (!value.is_array() || value.empty()) throw std::runtime_error("Enemy '" + id + "' has no moves");
        std::vector<EnemyMove> result;
        for (const json& item : value) result.push_back(readMove(item));
        return result;
    }
    void load(const std::string& path) {
        std::ifstream input(path);
        if (!input) throw std::runtime_error("Cannot open enemy data: " + path);
        json root;
        try { input >> root; }
        catch (const std::exception& error) { throw std::runtime_error("Invalid enemy data JSON: " + std::string(error.what())); }
        if (!root.contains("enemies") || !root["enemies"].is_object() || !root.contains("fights"))
            throw std::runtime_error("Enemy data must contain enemies and fights objects");
        enemies.clear();
        fights.clear();
        for (auto it = root["enemies"].begin(); it != root["enemies"].end(); ++it) {
            const std::string id = it.key();
            const json& value = it.value();
            EnemyDefinition definition;
            definition.id = id;
            definition.hp = value.at("hp").get<int>();
            definition.boss = value.value("boss", false);
            definition.start = value.at("start").get<std::vector<int>>();
            definition.moves = readMoves(value.at("moves"), id);
            if (value.contains("phase_two_moves")) definition.phaseTwoMoves = readMoves(value["phase_two_moves"], id + " phase two");
            if (definition.hp <= 0 || definition.start.empty()) throw std::runtime_error("Enemy '" + id + "' needs positive hp and start indices");
            for (int index : definition.start)
                if (index < 0 || index >= static_cast<int>(definition.moves.size())) throw std::runtime_error("Enemy '" + id + "' has invalid start move index");
            if (definition.boss && definition.phaseTwoMoves.empty()) throw std::runtime_error("Boss '" + id + "' needs phase_two_moves");
            enemies.emplace(id, std::move(definition));
        }
        for (const auto& [id, definition] : enemies) {
            auto checkSummons = [&](const std::vector<EnemyMove>& moves) {
                for (const EnemyMove& move : moves) for (const EnemyEffect& effect : move.effects)
                    if (effect.type == EnemyEffectType::Summon && !enemies.contains(effect.name))
                        throw std::runtime_error("Enemy '" + id + "' summons unknown enemy: " + effect.name);
            };
            checkSummons(definition.moves);
            checkSummons(definition.phaseTwoMoves);
        }
        for (auto it = root["fights"].begin(); it != root["fights"].end(); ++it) {
            std::string actName = it.key();
            if (actName.rfind("act", 0) != 0) throw std::runtime_error("Fight pool key must be actN: " + actName);
            int act = std::stoi(actName.substr(3));
            EnemyFightPools pools;
            auto readPool = [&](const char* name, auto& pool) {
                if (!it.value().contains(name)) return;
                std::set<EnemyFightPools::Fight> uniqueFights;
                for (const json& fight : it.value()[name]) {
                    EnemyFightPools::Fight ids = fight.get<EnemyFightPools::Fight>();
                    if (ids.empty() || ids.size() > SUMMON_LIMIT) throw std::runtime_error("Invalid fight in " + actName + "/" + name);
                    if (!uniqueFights.insert(ids).second) throw std::runtime_error("Duplicate fight in " + actName + "/" + name);
                    for (const std::string& id : ids)
                        if (!enemies.contains(id)) throw std::runtime_error("Unknown enemy name in fight pool: " + id);
                    pool.push_back(std::move(ids));
                }
            };
            readPool("easy", pools.easy); readPool("hard", pools.hard);
            readPool("elite", pools.elite); readPool("boss", pools.boss);
            if (pools.easy.size() < 5 || pools.hard.size() < 8 || pools.elite.empty() || pools.boss.size() < 2)
                throw std::runtime_error("Act " + std::to_string(act) + " needs 5 easy, 8 hard, an elite, and 2 boss fights");
            fights.emplace(act, std::move(pools));
        }
        if (fights.empty()) throw std::runtime_error("Enemy data has no act fight pools");
    }

    Enemy makeEnemy(const std::string& id, std::mt19937& rng) const {
        auto found = enemies.find(id);
        if (found == enemies.end()) throw std::runtime_error("Unknown enemy name: " + id);
        const EnemyDefinition& definition = found->second;
        std::uniform_int_distribution<int> pick(0, static_cast<int>(definition.start.size()) - 1);
        Enemy enemy;
        enemy.name = definition.id;
        enemy.hp = enemy.maxHp = definition.hp;
        enemy.boss = definition.boss;
        enemy.moves = definition.moves;
        enemy.phaseTwoMoves = definition.phaseTwoMoves;
        enemy.moveIndex = static_cast<size_t>(definition.start[pick(rng)]);
        return enemy;
    }
};
