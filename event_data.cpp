#pragma once
#include "json.hpp"
#include <algorithm>
#include <fstream>
#include <random>
#include <stdexcept>

using nlohmann::json;

struct EventOutcome {
    int weight = 1;
    int hpDelta = 0;
    int moneyDelta = 0;
};
struct EventChoice {
    std::string text;
    std::string description;
    int hpDelta = 0;
    int moneyDelta = 0;
    std::string itemId;
    bool fight = false;
    std::vector<EventOutcome> gamble;
};
struct EventDefinition {
    std::string id;
    std::string title;
    std::string requiresRelic;
    std::vector<EventChoice> choices;
};

struct EventData {
    std::vector<EventDefinition> events;
    void load(const std::string& path) {
        std::ifstream input(path);
        if (!input) throw std::runtime_error("Cannot open event data: " + path);
        json root;
        try { input >> root; }
        catch (const std::exception& error) { throw std::runtime_error("Invalid event data JSON: " + std::string(error.what())); }
        if (!root.contains("events") || !root["events"].is_array()) throw std::runtime_error("Event data must contain an events array");
        events.clear();
        for (const json& value : root["events"]) {
            EventDefinition event;
            event.id = value.at("id").get<std::string>();
            event.title = value.at("title").get<std::string>();
            event.requiresRelic = value.value("requires_relic", std::string{});
            for (const json& source : value.at("choices")) {
                EventChoice choice;
                choice.text = source.at("text").get<std::string>();
                choice.description = source.value("description", std::string{});
                choice.hpDelta = source.value("hp_delta", 0);
                choice.moneyDelta = source.value("money_delta", 0);
                choice.itemId = source.value("item_id", std::string{});
                choice.fight = source.value("fight", false);
                if (source.contains("gamble")) for (const json& outcome : source["gamble"])
                    choice.gamble.push_back({outcome.value("weight", 1), outcome.value("hp_delta", 0), outcome.value("money_delta", 0)});
                if (!choice.gamble.empty() && choice.fight) throw std::runtime_error("Event choice cannot both gamble and start a fight: " + event.id);
                event.choices.push_back(std::move(choice));
            }
            if (event.choices.size() < 2 || event.choices.size() > 3)
                throw std::runtime_error("Event must have two or three choices: " + event.id);
            events.push_back(std::move(event));
        }
        if (events.size() < 20) throw std::runtime_error("Event data must contain at least 20 events");
    }
    const EventDefinition& choose(std::mt19937& rng, const std::vector<std::string>& relics) const {
        std::vector<const EventDefinition*> eligible;
        for (const EventDefinition& event : events)
            if (event.requiresRelic.empty() || std::find(relics.begin(), relics.end(), event.requiresRelic) != relics.end())
                eligible.push_back(&event);
        if (eligible.empty()) throw std::runtime_error("No eligible events in event data");
        std::uniform_int_distribution<int> pick(0, static_cast<int>(eligible.size()) - 1);
        return *eligible[pick(rng)];
    }
};
