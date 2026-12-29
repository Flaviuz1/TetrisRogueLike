#pragma once
#include "board_scene.cpp"
#include "event_scene.cpp"
#include "shop_rest_scenes.cpp"
#include "save_game.cpp"

constexpr int MAP_STATUS_FONT_SIZE = 30;
constexpr int MAP_LEGEND_FONT_SIZE = 22;
constexpr int MAP_FLOOR_FONT_SIZE = 18;
constexpr int MAP_NODE_LABEL_SIZE = 18;
constexpr int MAP_LINE_WIDTH = 3;
constexpr int MAP_NODE_OUTLINE = 3;
constexpr int MAP_STATUS_X = 470;
constexpr int MAP_HP_X = 1620;
constexpr int MAP_HP_Y = 30;
constexpr int MAP_TITLE_X = 470;
constexpr int MAP_TITLE_Y = 90;
constexpr int MAP_TITLE_SIZE = 36;
constexpr int MAP_LABEL_OFFSET_X = 7;
constexpr int MAP_LABEL_OFFSET_Y = 9;
constexpr int MAP_FLOOR_X_OFFSET = 18;
constexpr float MAP_MAX_SCROLL = MAP_VIEW_TOP + MAP_NODE_RADIUS + MAP_NODE_JITTER_MAX - MAP_BASE_Y +
                                 (MAP_BOSS_FLOOR - 1) * MAP_FLOOR_GAP;
std::unique_ptr<Scene> createPauseScene(Game& game);

static Vector2 mapNodePosition(const MapNode& node, float scrollOffset) {
    float x = MAP_LEFT + node.column * MAP_COLUMN_GAP + node.offsetX * MAP_NODE_OFFSET_SCALE;
    float y = MAP_BASE_Y - (node.floor - 1) * MAP_FLOOR_GAP + scrollOffset + node.offsetY * MAP_NODE_OFFSET_SCALE;
    return { x, y };
}

static const char* mapNodeLabel(MapNodeType type) {
    switch (type) {
        case MapNodeType::Fight: return "F";
        case MapNodeType::Event: return "E";
        case MapNodeType::Shop: return "S";
        case MapNodeType::Rest: return "R";
        case MapNodeType::Lab: return "L";
        case MapNodeType::Elite: return "X";
        case MapNodeType::Boss: return "B";
    }
    return "?";
}

class MapNoticeScene : public Scene {
    std::string message;
public:
    explicit MapNoticeScene(std::string message) : message(std::move(message)) {}
    void update(Scenes& scenes) override {
        if (IsKeyPressed(KEY_ENTER) || clicked(RESULT_BUTTON)) scenes.pop();
    }
    void draw() const override {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, Fade(BLACK, 0.75f));
        DrawText(message.c_str(), RESULT_TEXT_X, RESULT_TEXT_Y, 42, WHITE);
        drawButton(RESULT_BUTTON, "Continue", DARKGREEN);
    }
};

class MapScene : public Scene {
    Game& game;
    float scrollOffset = 0;
    int resumeNode = -1;

    void scrollToCurrentFloor() {
        const MapNode* current = game.map.find(game.map.currentNode);
        if (!current) { scrollOffset = 0; return; }
        float currentY = MAP_BASE_Y - (current->floor - 1) * MAP_FLOOR_GAP;
        scrollOffset = std::clamp(MAP_VIEW_CENTER - currentY, 0.0f, MAP_MAX_SCROLL);
    }

    bool canVisit(const MapNode& node) const {
        if (game.map.currentNode < 0) return node.floor == 1;
        const MapNode* current = game.map.find(game.map.currentNode);
        return current && std::find(current->next.begin(), current->next.end(), node.id) != current->next.end();
    }
    void enterNode(MapNode& node, Scenes& scenes) {
        game.map.currentNode = node.id;
        node.visited = true;
        saveRun(game, node.id);
        switch (node.type) {
            case MapNodeType::Fight:
                scenes.push(std::make_unique<BoardScene>(game));
                break;
            case MapNodeType::Boss:
                scenes.push(std::make_unique<BoardScene>(game, true));
                break;
            case MapNodeType::Elite:
                scenes.push(std::make_unique<BoardScene>(game, false, true));
                break;
            case MapNodeType::Lab:
                scenes.push(std::make_unique<LabScene>(game));
                break;
            case MapNodeType::Event:
                scenes.push(std::make_unique<EventScene>(game));
                break;
            case MapNodeType::Shop:
                scenes.push(std::make_unique<ShopScene>(game));
                break;
            case MapNodeType::Rest:
                scenes.push(std::make_unique<RestScene>(game));
                break;
        }
    }

public:
    explicit MapScene(Game& game, bool createNewRun = true, int resumeNode = -1) : game(game), resumeNode(resumeNode) {
        if (createNewRun) game.newRun(CLASSIC_DECK);
    }
    void resume() override { scrollToCurrentFloor(); }

    void update(Scenes& scenes) override {
        if (IsKeyPressed(KEY_ESCAPE)) { scenes.push(createPauseScene(game)); return; }
        if (resumeNode >= 0) {
            if (MapNode* node = game.map.find(resumeNode)) enterNode(*node, scenes);
            resumeNode = -1;
            return;
        }
        if (IsKeyPressed(KEY_D) || clicked(DECK_VIEW_BUTTON)) {
            scenes.push(std::make_unique<DeckViewerScene>(game));
            return;
        }
        if (IsKeyPressed(KEY_G) || clicked(RELIC_VIEW_BUTTON)) {
            scenes.push(std::make_unique<RelicViewerScene>(game));
            return;
        }
        Vector2 mouse = GetMousePosition();
        Rectangle mapViewport{ static_cast<float>(SIDE_PANEL_W), MAP_VIEW_TOP,
                               SCREEN_W - SIDE_PANEL_W, MAP_VIEW_BOTTOM - MAP_VIEW_TOP };
        if (CheckCollisionPointRec(mouse, mapViewport)) {
            scrollOffset = std::clamp(scrollOffset + GetMouseWheelMove() * MAP_SCROLL_SPEED,
                                      0.0f, MAP_MAX_SCROLL);
        }
        if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || !CheckCollisionPointRec(mouse, mapViewport)) return;
        for (auto& node : game.map.nodes) {
            if (canVisit(node) && CheckCollisionPointCircle(mouse, mapNodePosition(node, scrollOffset), MAP_NODE_RADIUS)) {
                enterNode(node, scenes);
                return;
            }
        }
    }

    void draw() const override {
        DrawRectangle(0, 0, SIDE_PANEL_W, SCREEN_H, Fade(DARKGRAY, 0.6f));
        DrawText(TextFormat("Act %d map", game.currentAct), MAP_TITLE_X, MAP_TITLE_Y, MAP_TITLE_SIZE, WHITE);
        DrawText(TextFormat("HP: %d", game.hp), MAP_HP_X, MAP_HP_Y, MAP_STATUS_FONT_SIZE, WHITE);
        DrawText(TextFormat("Money: $%d", game.money), MAP_HP_X, MAP_HP_Y + 42, MAP_STATUS_FONT_SIZE, GOLD);
        DrawText(TextFormat("Relics: %d", static_cast<int>(game.relics.size())), MAP_HP_X, MAP_HP_Y + 84, MAP_STATUS_FONT_SIZE, YELLOW);
        drawButton(DECK_VIEW_BUTTON, "Deck (D)", DARKBLUE);
        drawButton(RELIC_VIEW_BUTTON, TextFormat("Relics (G): %d", static_cast<int>(game.relics.size())), PURPLE);
        DrawText("F Fight   X Elite   E Event   S Shop   R Rest   L Lab   B Boss", MAP_TITLE_X, MAP_LEGEND_Y, MAP_LEGEND_FONT_SIZE, GRAY);

        BeginScissorMode(SIDE_PANEL_W, static_cast<int>(MAP_VIEW_TOP),
                         SCREEN_W - SIDE_PANEL_W, static_cast<int>(MAP_VIEW_BOTTOM - MAP_VIEW_TOP));
        for (const auto& node : game.map.nodes) {
            Vector2 from = mapNodePosition(node, scrollOffset);
            for (int next : node.next) {
                const MapNode* destination = game.map.find(next);
                if (!destination) continue;
                Vector2 to = mapNodePosition(*destination, scrollOffset);
                bool visitedEdge = node.visited && destination->visited;
                bool availableEdge = canVisit(node) && destination->floor == node.floor + 1;
                DrawLineEx(from, to, MAP_LINE_WIDTH, visitedEdge ? GOLD : availableEdge ? SKYBLUE : DARKGRAY);
            }
        }

        for (int floor = 1; floor <= MAP_BOSS_FLOOR; ++floor) {
            float y = MAP_BASE_Y - (floor - 1) * MAP_FLOOR_GAP + scrollOffset;
            DrawText(TextFormat("%d", floor), MAP_FLOOR_LABEL_X, static_cast<int>(y - MAP_FLOOR_X_OFFSET), MAP_FLOOR_FONT_SIZE, GRAY);
        }
        for (const auto& node : game.map.nodes) {
            Vector2 position = mapNodePosition(node, scrollOffset);
            bool active = canVisit(node);
            Color color = node.visited ? GOLD : active ? (node.type == MapNodeType::Elite ? ORANGE : SKYBLUE) : DARKGRAY;
            DrawCircleV(position, MAP_NODE_RADIUS, color);
            DrawCircleLines(static_cast<int>(position.x), static_cast<int>(position.y), MAP_NODE_RADIUS, WHITE);
            const char* label = mapNodeLabel(node.type);
            DrawText(label, static_cast<int>(position.x) - MAP_LABEL_OFFSET_X,
                     static_cast<int>(position.y) - MAP_LABEL_OFFSET_Y, MAP_NODE_LABEL_SIZE, BLACK);
        }
        EndScissorMode();
        const MapNode* current = game.map.find(game.map.currentNode);
        if (current) DrawText(TextFormat("Current floor: %d", current->floor), MAP_STATUS_X, MAP_STATUS_Y, MAP_STATUS_FONT_SIZE, WHITE);
        else DrawText("Choose a floor 1 fight", MAP_STATUS_X, MAP_STATUS_Y, MAP_STATUS_FONT_SIZE, WHITE);
    }
};

#include "run_scenes.cpp"
