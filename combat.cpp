#pragma once
#include <algorithm>
#include <string>
#include <vector>

struct Enemy {
    std::string name;
    int hp = 0;
    int damage = 0;
};

struct Combat {
    std::vector<Enemy> enemies;

    void startFight1() { enemies = {{"Enemy 1", 1000, 400}, {"Enemy 2", 1000, 400}}; }
    void startBossFight() { enemies = {{"Boss", 6000, 1500}}; }
    int incoming() const {
        int total = 0;
        for (const auto& enemy : enemies) if (enemy.hp > 0) total += enemy.damage;
        return total;
    }
    int attackFor(int score) const { return std::max(0, score - incoming()); }
    bool won() const {
        return std::none_of(enemies.begin(), enemies.end(), [](const Enemy& enemy) { return enemy.hp > 0; });
    }
    void damageEnemy(int target, int damage) {
        if (damage <= 0 || target < 0 || target >= static_cast<int>(enemies.size())) return;
        for (int step = 0; step < static_cast<int>(enemies.size()) && damage > 0; ++step) {
            Enemy& enemy = enemies[(target + step) % enemies.size()];
            if (enemy.hp <= 0) continue;
            int dealt = std::min(enemy.hp, damage);
            enemy.hp -= dealt;
            damage -= dealt;
        }
    }
    void splitDamage(int damage) {
        while (damage > 0) {
            int alive = 0;
            for (const auto& enemy : enemies) if (enemy.hp > 0) ++alive;
            if (!alive) break;
            int share = std::max(1, damage / alive);
            int spent = 0;
            for (auto& enemy : enemies) {
                if (enemy.hp <= 0 || damage <= 0) continue;
                int dealt = std::min({enemy.hp, share, damage});
                enemy.hp -= dealt;
                damage -= dealt;
                spent += dealt;
            }
            if (!spent) break;
        }
    }
};
