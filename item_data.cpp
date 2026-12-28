#pragma once
#include "decks.h"
#include "json.hpp"
#include <fstream>
#include <map>
#include <stdexcept>

using nlohmann::json;

struct ItemDefinition {
    std::string id;
    std::string kind;
    std::string rarity;
    int price = 0;
    std::string effect;
    Shape shape;
};

inline SquareMod cellEffectFromName(const std::string& value) {
    static const std::map<std::string, SquareMod> effects = {
        {"Strong", SquareMod::Strong}, {"TeamPlayer", SquareMod::TeamPlayer}, {"Couple", SquareMod::Couple},
        {"Charisma", SquareMod::Charisma}, {"BleedingEdge", SquareMod::BleedingEdge},
        {"SleepingPills", SquareMod::SleepingPills}, {"PackOf6", SquareMod::PackOf6},
        {"Phantom", SquareMod::Phantom}, {"Levitate", SquareMod::Levitate}
    };
    auto found = effects.find(value);
    if (found == effects.end()) throw std::runtime_error("Unknown cell effect in items data: " + value);
    return found->second;
}
inline PieceMod pieceEffectFromName(const std::string& value) {
    static const std::map<std::string, PieceMod> effects = {
        {"MagicFamily", PieceMod::MagicFamily}, {"United", PieceMod::United}, {"LazyGenius", PieceMod::LazyGenius},
        {"Wordle", PieceMod::Wordle}, {"NoTax", PieceMod::NoTax}, {"Vodka", PieceMod::Vodka}, {"Bribe", PieceMod::Bribe}
    };
    auto found = effects.find(value);
    if (found == effects.end()) throw std::runtime_error("Unknown piece effect in items data: " + value);
    return found->second;
}
inline TileEffect tileEffectFromName(const std::string& value) {
    static const std::map<std::string, TileEffect> effects = {
        {"Buff", TileEffect::Buff}, {"Claustrophobic", TileEffect::Claustrophobic}, {"Excel", TileEffect::Excel},
        {"HoldEm", TileEffect::HoldEm}, {"BigBoy", TileEffect::BigBoy}, {"Mad", TileEffect::Mad},
        {"Stack", TileEffect::Stack},
        {"Bath", TileEffect::Bath}, {"HardWork", TileEffect::HardWork}, {"Block", TileEffect::Block},
        {"Debuff", TileEffect::Debuff}, {"MassiveDebuff", TileEffect::MassiveDebuff}, {"Cancel", TileEffect::Cancel},
        {"Thorns", TileEffect::Thorns}
    };
    auto found = effects.find(value);
    if (found == effects.end()) throw std::runtime_error("Unknown tile effect in items data: " + value);
    return found->second;
}

struct ItemData {
    std::map<std::string, ItemDefinition> items;
    void load(const std::string& path) {
        std::ifstream input(path);
        if (!input) throw std::runtime_error("Cannot open item data: " + path);
        json root;
        try { input >> root; }
        catch (const std::exception& error) { throw std::runtime_error("Invalid item data JSON: " + std::string(error.what())); }
        if (!root.contains("items") || !root["items"].is_array()) throw std::runtime_error("Item data must contain an items array");
        items.clear();
        for (const json& value : root["items"]) {
            ItemDefinition item;
            item.id = value.at("id").get<std::string>();
            item.kind = value.at("kind").get<std::string>();
            item.rarity = value.at("rarity").get<std::string>();
            item.price = value.at("price").get<int>();
            if (item.price < 0) throw std::runtime_error("Negative price for item: " + item.id);
            if (item.kind == "piece" || item.kind == "addon") {
                for (const json& cell : value.at("shape")) {
                    std::vector<int> coords = cell.get<std::vector<int>>();
                    if (coords.size() != 2) throw std::runtime_error("Invalid cell in piece shape: " + item.id);
                    item.shape.push_back({coords[0], coords[1]});
                }
                if (item.shape.empty()) throw std::runtime_error("Empty piece shape: " + item.id);
            } else if (item.kind == "cell_effect") {
                item.effect = value.at("effect").get<std::string>();
                (void)cellEffectFromName(item.effect);
            } else if (item.kind == "piece_effect") {
                item.effect = value.at("effect").get<std::string>();
                (void)pieceEffectFromName(item.effect);
            } else if (item.kind == "tile_effect") {
                item.effect = value.at("effect").get<std::string>();
                (void)tileEffectFromName(item.effect);
            } else if (item.kind != "relic") throw std::runtime_error("Unknown item kind: " + item.kind);
            if (!items.emplace(item.id, std::move(item)).second) throw std::runtime_error("Duplicate item id in data: " + value.at("id").get<std::string>());
        }
        if (items.empty()) throw std::runtime_error("Item data has no items");
    }
    const ItemDefinition& get(const std::string& id) const {
        auto found = items.find(id);
        if (found == items.end()) throw std::runtime_error("Unknown item id: " + id);
        return found->second;
    }
    std::vector<std::string> idsOfKind(const std::string& kind) const {
        std::vector<std::string> result;
        for (const auto& [id, item] : items) if (item.kind == kind) result.push_back(id);
        return result;
    }
};
