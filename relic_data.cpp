#pragma once
#include "json.hpp"
#include <fstream>
#include <map>
#include <set>
#include <stdexcept>

using nlohmann::json;

struct RelicDefinition {
    std::string id;
    std::string name;
    std::string tooltip;
    char icon = '?';
    std::string hook;
    std::string effect;
    int value = 0;
    std::string rarity;
    int price = 0;
};
struct RelicData {
    std::map<std::string, RelicDefinition> relics;
    void load(const std::string& path) {
        std::ifstream input(path);
        if (!input) throw std::runtime_error("Cannot open relic data: " + path);
        json root;
        try { input >> root; }
        catch (const std::exception& error) { throw std::runtime_error("Invalid relic data JSON: " + std::string(error.what())); }
        if (!root.contains("relics") || !root["relics"].is_array()) throw std::runtime_error("Relic data must contain a relics array");
        relics.clear();
        for (const json& value : root["relics"]) {
            RelicDefinition relic;
            relic.id = value.at("id").get<std::string>();
            relic.name = value.at("name").get<std::string>();
            relic.tooltip = value.at("tooltip").get<std::string>();
            std::string icon = value.at("icon").get<std::string>();
            if (icon.size() != 1) throw std::runtime_error("Relic icon must be one character: " + relic.id);
            relic.icon = icon[0];
            relic.hook = value.at("hook").get<std::string>();
            static const std::set<std::string> validHooks{"fight_start", "piece_placed", "scoring", "turn_end", "damage_taken", "shop"};
            if (!validHooks.contains(relic.hook)) throw std::runtime_error("Unknown relic hook for " + relic.id + ": " + relic.hook);
            relic.effect = value.at("effect").get<std::string>();
            relic.value = value.value("value", 0);
            relic.rarity = value.at("rarity").get<std::string>();
            relic.price = value.at("price").get<int>();
            if (relic.price < 0) throw std::runtime_error("Negative relic price: " + relic.id);
            if (!relics.emplace(relic.id, std::move(relic)).second) throw std::runtime_error("Duplicate relic id in data: " + value.at("id").get<std::string>());
        }
        if (relics.size() < 30) throw std::runtime_error("At least 30 relics are required");
    }
    const RelicDefinition& get(const std::string& id) const {
        auto found = relics.find(id);
        if (found == relics.end()) throw std::runtime_error("Unknown relic id: " + id);
        return found->second;
    }
};
