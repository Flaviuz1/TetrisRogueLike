#pragma once
#include "game.cpp"
#include "json.hpp"
#include <fstream>
#include <sstream>

using nlohmann::json;
constexpr const char* RUN_SAVE_PATH = "save.json";
constexpr const char* ASCENSION_SAVE_PATH = "ascension.json";

inline json savePiece(const Piece& piece) {
    json cells = json::array();
    for (const Cell& cell : piece.cells) cells.push_back({cell.x, cell.y, static_cast<int>(cell.mod)});
    return {{"id",piece.id},{"cells",cells},{"mod",static_cast<int>(piece.mod)},
            {"cantPlace",piece.cannotPlaceThisTurn},{"relicBonus",piece.relicBonusChips}};
}
inline Piece loadPiece(const json& value) {
    Piece piece;
    piece.id = value.at("id").get<int>();
    piece.mod = static_cast<PieceMod>(value.at("mod").get<int>());
    piece.cannotPlaceThisTurn = value.value("cantPlace", false);
    piece.relicBonusChips = value.value("relicBonus", 0);
    for (const json& cell : value.at("cells"))
        piece.cells.push_back({cell.at(0).get<int>(), cell.at(1).get<int>(), static_cast<SquareMod>(cell.at(2).get<int>())});
    piece.pos = piece.home;
    piece.target = piece.home;
    return piece;
}
inline json savePieces(const std::vector<Piece>& pieces) {
    json result = json::array();
    for (const Piece& piece : pieces) result.push_back(savePiece(piece));
    return result;
}
inline std::vector<Piece> loadPieces(const json& value) {
    std::vector<Piece> result;
    for (const json& item : value) result.push_back(loadPiece(item));
    return result;
}
inline json saveFightPools(const std::map<int, EnemyFightPools>& pools) {
    json result = json::object();
    auto savePool = [](const std::vector<EnemyFightPools::Fight>& source) {
        json pool = json::array();
        for (const auto& fight : source) pool.push_back(fight);
        return pool;
    };
    for (const auto& [act, pool] : pools)
        result[std::to_string(act)] = {{"easy",savePool(pool.easy)},{"hard",savePool(pool.hard)},
                                      {"elite",savePool(pool.elite)},{"boss",savePool(pool.boss)}};
    return result;
}
inline std::vector<EnemyFightPools::Fight> loadFightPool(const json& value) {
    std::vector<EnemyFightPools::Fight> result;
    for (const json& fight : value) result.push_back(fight.get<EnemyFightPools::Fight>());
    return result;
}
inline void saveRun(const Game& game, int pendingNode) {
    json nodes = json::array();
    for (const MapNode& node : game.map.nodes)
        nodes.push_back({{"id",node.id},{"floor",node.floor},{"column",node.column},{"type",static_cast<int>(node.type)},
                         {"x",node.offsetX},{"y",node.offsetY},{"next",node.next},{"previous",node.previous},{"visited",node.visited}});
    std::ostringstream randomState;
    randomState << game.rng;
    json upgrades = json::array();
    for (const Game::TileUpgrade& upgrade : game.tileUpgrades)
        upgrades.push_back({static_cast<int>(upgrade.effect),upgrade.at.x,upgrade.at.y});
    json save = {{"version",1},{"pendingNode",pendingNode},{"draw",savePieces(game.drawPile)},
                 {"hand",savePieces(game.hand)},{"discard",savePieces(game.discard)},{"addons",savePieces(game.addons)},
                 {"upgrades",upgrades},{"currentAct",game.currentAct},{"normalFightsStarted",game.normalFightsStarted},
                 {"ascension",game.ascension},{"hp",game.hp},{"money",game.money},{"nextId",game.nextId},
                 {"effectsEnabled",game.effectsEnabled},{"secondWindUsed",game.secondWindUsed},
                 {"emergencyKitUsed",game.emergencyKitUsed},{"piecesRemoved",game.piecesRemoved},
                 {"relics",game.relics},{"ownedEffects",game.ownedEffects},{"rng",randomState.str()},
                 {"nodes",nodes},{"currentNode",game.map.currentNode},{"remainingFights",saveFightPools(game.remainingFights)}};
    std::ofstream output(RUN_SAVE_PATH);
    if (!output) throw std::runtime_error("Cannot write run save: " + std::string(RUN_SAVE_PATH));
    output << save.dump(2);
}
inline bool loadRun(Game& game, int& pendingNode) {
    std::ifstream input(RUN_SAVE_PATH);
    if (!input) return false;
    json save;
    try { input >> save; }
    catch (const std::exception& error) { throw std::runtime_error("Invalid run save: " + std::string(error.what())); }
    if (save.value("version", 0) != 1) throw std::runtime_error("Unsupported run save version");
    game.drawPile = loadPieces(save.at("draw"));
    game.hand = loadPieces(save.at("hand"));
    game.discard = loadPieces(save.at("discard"));
    game.addons = loadPieces(save.at("addons"));
    game.tileUpgrades.clear();
    for (const json& item : save.at("upgrades"))
        game.tileUpgrades.push_back({static_cast<TileEffect>(item.at(0).get<int>()),{item.at(1).get<int>(),item.at(2).get<int>()}});
    game.currentAct = save.at("currentAct").get<int>();
    game.board = Board{};
    game.board.size = game.currentAct + 3;
    game.normalFightsStarted = save.at("normalFightsStarted").get<int>();
    game.ascension = save.value("ascension", 0);
    game.hp = save.at("hp").get<int>();
    game.money = save.at("money").get<int>();
    game.nextId = save.at("nextId").get<int>();
    game.effectsEnabled = save.at("effectsEnabled").get<bool>();
    game.secondWindUsed = save.at("secondWindUsed").get<bool>();
    game.emergencyKitUsed = save.at("emergencyKitUsed").get<bool>();
    game.piecesRemoved = save.at("piecesRemoved").get<int>();
    game.relics = save.at("relics").get<std::vector<std::string>>();
    game.ownedEffects = save.at("ownedEffects").get<std::vector<std::string>>();
    std::istringstream randomState(save.at("rng").get<std::string>());
    randomState >> game.rng;
    game.map.nodes.clear();
    for (const json& item : save.at("nodes")) {
        MapNode node;
        node.id = item.at("id").get<int>(); node.floor = item.at("floor").get<int>();
        node.column = item.at("column").get<int>(); node.type = static_cast<MapNodeType>(item.at("type").get<int>());
        node.offsetX = item.at("x").get<float>(); node.offsetY = item.at("y").get<float>();
        node.next = item.at("next").get<std::vector<int>>(); node.previous = item.at("previous").get<std::vector<int>>();
        node.visited = item.at("visited").get<bool>(); game.map.nodes.push_back(std::move(node));
    }
    game.map.currentNode = save.at("currentNode").get<int>();
    game.remainingFights.clear();
    for (auto it = save.at("remainingFights").begin(); it != save.at("remainingFights").end(); ++it) {
        int act = std::stoi(it.key());
        EnemyFightPools pool;
        pool.easy = loadFightPool(it.value().at("easy")); pool.hard = loadFightPool(it.value().at("hard"));
        pool.elite = loadFightPool(it.value().at("elite")); pool.boss = loadFightPool(it.value().at("boss"));
        game.remainingFights[act] = std::move(pool);
    }
    pendingNode = save.at("pendingNode").get<int>();
    return true;
}
inline int unlockedAscension() {
    std::ifstream input(ASCENSION_SAVE_PATH);
    int unlocked = 0;
    if (input) input >> unlocked;
    return std::clamp(unlocked, 0, 8);
}
inline void unlockAscension(int completed) {
    std::ofstream output(ASCENSION_SAVE_PATH);
    if (output) output << std::clamp(std::max(unlockedAscension(), completed + 1), 0, 8);
}
