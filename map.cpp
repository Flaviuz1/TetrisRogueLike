#pragma once
#include <algorithm>
#include <array>
#include <random>
#include <vector>

constexpr int MAP_COLUMNS = 7;
constexpr int MAP_FLOORS = 12;
constexpr int MAP_PATHS = 6;
constexpr int MAP_BOSS_FLOOR = MAP_FLOORS + 1;
constexpr int MAP_FIRST_COLUMN = 0;
constexpr int MAP_LAST_COLUMN = MAP_COLUMNS - 1;
constexpr int MAP_STEP_MIN = -1;
constexpr int MAP_STEP_MAX = 1;
constexpr int MAP_OFFSET_MIN = -14;
constexpr int MAP_OFFSET_MAX = 14;
constexpr int MAP_MIN_SHOPS = 2;
constexpr int MAP_MIN_LABS = 2;
constexpr int MAP_MIN_RANDOM_RESTS = 2;
constexpr int MAP_FIGHT_WEIGHT = 55;
constexpr int MAP_EVENT_WEIGHT = 20;
constexpr int MAP_SHOP_WEIGHT = 10;
constexpr int MAP_REST_WEIGHT = 10;
constexpr int MAP_LAB_WEIGHT = 5;
constexpr int MAP_ELITE_CHANCE_PERCENT = 12;
constexpr int MAP_ELITE_FIRST_FLOOR = 5;
constexpr int MAP_PERCENT_BASE = 100;
constexpr int MAP_TOTAL_WEIGHT = MAP_FIGHT_WEIGHT + MAP_EVENT_WEIGHT + MAP_SHOP_WEIGHT + MAP_REST_WEIGHT + MAP_LAB_WEIGHT;

enum class MapNodeType { Fight, Event, Shop, Rest, Lab, Elite, Boss };

struct MapNode {
    int id = -1;
    int floor = 0;
    int column = 0;
    MapNodeType type = MapNodeType::Fight;
    float offsetX = 0;
    float offsetY = 0;
    std::vector<int> next;
    std::vector<int> previous;
    bool visited = false;
};

constexpr int MAP_MIN_NODES_PER_FLOOR = 3;
constexpr int MAP_MIN_FLOOR_SPAN = 3;   // columns between the leftmost and rightmost node

using MapPaths = std::array<std::array<int, MAP_PATHS>, MAP_FLOORS>;

// Each path wanders on its own, and may not cross an edge an earlier path made.
static MapPaths walkMapPaths(std::mt19937& rng) {
    MapPaths paths{};
    std::uniform_int_distribution<int> startColumn(MAP_FIRST_COLUMN, MAP_LAST_COLUMN);
    for (int path = 0; path < MAP_PATHS; ++path) {
        do { paths[0][path] = startColumn(rng); }
        while (path == 1 && paths[0][1] == paths[0][0]);

        for (int floor = 1; floor < MAP_FLOORS; ++floor) {
            int from = paths[floor - 1][path];
            std::array<int, 3> choices{};
            int count = 0;
            for (int step = MAP_STEP_MIN; step <= MAP_STEP_MAX; ++step) {
                int to = from + step;
                if (to < MAP_FIRST_COLUMN || to > MAP_LAST_COLUMN) continue;
                bool crosses = false;
                for (int other = 0; other < path; ++other) {
                    int a = paths[floor - 1][other], b = paths[floor][other];
                    if ((a < from && b > to) || (a > from && b < to)) crosses = true;
                }
                if (!crosses) choices[count++] = to;   // going straight never crosses
            }
            std::uniform_int_distribution<int> pick(0, count - 1);
            paths[floor][path] = choices[pick(rng)];
        }
    }
    return paths;
}

// Rejects maps that pinch into a thin corridor anywhere.
static bool mapWideEnough(const MapPaths& paths) {
    for (const auto& floor : paths) {
        auto sorted = floor;
        std::sort(sorted.begin(), sorted.end());
        int unique = 1;
        for (int i = 1; i < MAP_PATHS; ++i) unique += sorted[i] != sorted[i - 1];
        if (unique < MAP_MIN_NODES_PER_FLOOR) return false;
        if (sorted.back() - sorted.front() < MAP_MIN_FLOOR_SPAN) return false;
    }
    return true;
}

struct RunMap {
    std::vector<MapNode> nodes;
    int currentNode = -1;

    MapNode* find(int id) {
        for (auto& node : nodes) if (node.id == id) return &node;
        return nullptr;
    }
    const MapNode* find(int id) const {
        for (const auto& node : nodes) if (node.id == id) return &node;
        return nullptr;
    }
    void generate(std::mt19937& rng) {
        nodes.clear();
        currentNode = -1;
        MapPaths paths = walkMapPaths(rng);
        while (!mapWideEnough(paths)) paths = walkMapPaths(rng);

        std::array<std::array<int, MAP_COLUMNS>, MAP_FLOORS + 1> ids{};
        for (auto& floorIds : ids) floorIds.fill(-1);
        std::uniform_int_distribution<int> offsetDistribution(MAP_OFFSET_MIN, MAP_OFFSET_MAX);
        for (int floor = 0; floor < MAP_FLOORS; ++floor) {
            for (int path = 0; path < MAP_PATHS; ++path) {
                int column = paths[floor][path];
                if (ids[floor][column] < 0) {
                    int id = static_cast<int>(nodes.size());
                    ids[floor][column] = id;
                    nodes.push_back({id, floor + 1, column, MapNodeType::Fight,
                                     static_cast<float>(offsetDistribution(rng)),
                                     static_cast<float>(offsetDistribution(rng))});
                }
            }
        }
        int bossId = static_cast<int>(nodes.size());
        nodes.push_back({bossId, MAP_BOSS_FLOOR, MAP_COLUMNS / 2, MapNodeType::Boss,
                         static_cast<float>(offsetDistribution(rng)),
                         static_cast<float>(offsetDistribution(rng))});
        for (int path = 0; path < MAP_PATHS; ++path) {
            for (int floor = 0; floor < MAP_FLOORS; ++floor) {
                int from = ids[floor][paths[floor][path]];
                int to = floor + 1 == MAP_FLOORS ? bossId : ids[floor + 1][paths[floor + 1][path]];
                auto& next = nodes[from].next;
                if (std::find(next.begin(), next.end(), to) == next.end()) {
                    next.push_back(to);
                    nodes[to].previous.push_back(from);
                }
            }
        }

        for (auto& node : nodes) {
            if (node.floor == 1) node.type = MapNodeType::Fight;
            else if (node.floor == MAP_FLOORS) node.type = MapNodeType::Rest;
            else if (node.floor == MAP_BOSS_FLOOR) node.type = MapNodeType::Boss;
            else {
                std::vector<MapNodeType> allowed{MapNodeType::Fight, MapNodeType::Event,
                    MapNodeType::Shop, MapNodeType::Rest, MapNodeType::Lab};
                if (node.floor == MAP_FLOORS - 1) std::erase(allowed, MapNodeType::Rest);
                std::erase_if(allowed, [&](MapNodeType type) {
                    if (type != MapNodeType::Shop && type != MapNodeType::Rest && type != MapNodeType::Lab) return false;
                    for (int previous : node.previous) if (nodes[previous].type == type) return true;
                    return false;
                });
                std::vector<int> weights;
                int total = 0;
                for (MapNodeType type : allowed) {
                    int weight = type == MapNodeType::Fight ? MAP_FIGHT_WEIGHT :
                        type == MapNodeType::Event ? MAP_EVENT_WEIGHT :
                        type == MapNodeType::Shop ? MAP_SHOP_WEIGHT :
                        type == MapNodeType::Rest ? MAP_REST_WEIGHT : MAP_LAB_WEIGHT;
                    weights.push_back(weight);
                    total += weight;
                }
                std::uniform_int_distribution<int> typeDistribution(1, total);
                int roll = typeDistribution(rng);
                size_t selected = 0;
                while (selected + 1 < weights.size() && roll > weights[selected]) {
                    roll -= weights[selected++];
                }
                node.type = allowed[selected];
            }
        }

        auto canAssign = [&](const MapNode& node, MapNodeType type) {
            if (type == MapNodeType::Rest && node.floor == MAP_FLOORS - 1) return false;
            for (int neighbor : node.previous) if (nodes[neighbor].type == type) return false;
            for (int neighbor : node.next) if (nodes[neighbor].type == type) return false;
            return true;
        };
        auto ensureTypeCount = [&](MapNodeType type, int required, bool randomRest) {
            auto countType = [&]() {
                int count = 0;
                for (const auto& node : nodes)
                    if (node.type == type && (!randomRest || (node.floor > 1 && node.floor < MAP_FLOORS))) ++count;
                return count;
            };
            while (countType() < required) {
                std::vector<int> candidates;
                for (const auto& node : nodes)
                    if (node.type == MapNodeType::Fight && node.floor > 1 && node.floor < MAP_FLOORS && canAssign(node, type))
                        candidates.push_back(node.id);
                if (candidates.empty()) break;
                std::shuffle(candidates.begin(), candidates.end(), rng);
                nodes[candidates.front()].type = type;
            }
        };
        ensureTypeCount(MapNodeType::Shop, MAP_MIN_SHOPS, false);
        ensureTypeCount(MapNodeType::Lab, MAP_MIN_LABS, false);
        ensureTypeCount(MapNodeType::Rest, MAP_MIN_RANDOM_RESTS, true);
        std::vector<int> eliteCandidates;
        int eliteCount = 0;
        std::uniform_int_distribution<int> eliteRoll(1, MAP_PERCENT_BASE);
        for (const MapNode& node : nodes)
            if (node.floor >= MAP_ELITE_FIRST_FLOOR && node.floor < MAP_FLOORS && node.type == MapNodeType::Fight)
                eliteCandidates.push_back(node.id);
        for (int id : eliteCandidates) if (eliteRoll(rng) <= MAP_ELITE_CHANCE_PERCENT) {
            nodes[id].type = MapNodeType::Elite;
            ++eliteCount;
        }
        if (eliteCount == 0 && !eliteCandidates.empty()) {
            std::uniform_int_distribution<int> choose(0, static_cast<int>(eliteCandidates.size()) - 1);
            nodes[eliteCandidates[choose(rng)]].type = MapNodeType::Elite;
        }
    }
};
