#pragma once
#include "board_scene.cpp"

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
constexpr int MAP_FLOOR_X_OFFSET = 45;

static Vector2 mapNodePosition(const MapNode& node) {
    float x = MAP_LEFT + node.column * MAP_COLUMN_GAP + node.offsetX * MAP_NODE_OFFSET_SCALE;
    float y = SCREEN_H - MAP_TOP - (node.floor - 1) * MAP_FLOOR_GAP + node.offsetY * MAP_NODE_OFFSET_SCALE;
    return { x, y };
}

static const char* mapNodeLabel(MapNodeType type) {
    switch (type) {
        case MapNodeType::Fight: return "F";
        case MapNodeType::Event: return "E";
        case MapNodeType::Shop: return "S";
        case MapNodeType::Rest: return "R";
        case MapNodeType::Lab: return "L";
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

    bool canVisit(const MapNode& node) const {
        if (game.map.currentNode < 0) return node.floor == 1;
        const MapNode* current = game.map.find(game.map.currentNode);
        return current && std::find(current->next.begin(), current->next.end(), node.id) != current->next.end();
    }
    void enterNode(MapNode& node, Scenes& scenes) {
        game.map.currentNode = node.id;
        node.visited = true;
        switch (node.type) {
            case MapNodeType::Fight:
                scenes.push(std::make_unique<BoardScene>(game));
                break;
            case MapNodeType::Boss:
                scenes.push(std::make_unique<BoardScene>(game, true));
                break;
            case MapNodeType::Lab:
                scenes.push(std::make_unique<LabScene>(game));
                break;
            case MapNodeType::Shop:
            case MapNodeType::Event:
                scenes.push(std::make_unique<MapNoticeScene>("Coming soon"));
                break;
            case MapNodeType::Rest: {
                constexpr int healAmount = HEAL_BASE_HP * HEAL_PERCENT / 100;
                game.hp = std::min(HEAL_BASE_HP, game.hp + healAmount);
                scenes.push(std::make_unique<MapNoticeScene>("Rested. HP restored."));
                break;
            }
        }
    }

public:
    explicit MapScene(Game& game) : game(game) { game.newRun(CLASSIC_DECK); }

    void update(Scenes& scenes) override {
        if (!IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) return;
        for (auto& node : game.map.nodes) {
            if (canVisit(node) && CheckCollisionPointCircle(GetMousePosition(), mapNodePosition(node), MAP_NODE_RADIUS)) {
                enterNode(node, scenes);
                return;
            }
        }
    }

    void draw() const override {
        DrawRectangle(0, 0, SIDE_PANEL_W, SCREEN_H, Fade(DARKGRAY, 0.6f));
        DrawText("Run map", MAP_TITLE_X, MAP_TITLE_Y, MAP_TITLE_SIZE, WHITE);
        DrawText(TextFormat("HP: %d", game.hp), MAP_HP_X, MAP_HP_Y, MAP_STATUS_FONT_SIZE, WHITE);
        DrawText("F Fight   E Event   S Shop   R Rest   L Lab   B Boss", MAP_TITLE_X, MAP_LEGEND_Y, MAP_LEGEND_FONT_SIZE, GRAY);

        for (const auto& node : game.map.nodes) {
            Vector2 from = mapNodePosition(node);
            for (int next : node.next) {
                const MapNode* destination = game.map.find(next);
                if (!destination) continue;
                Vector2 to = mapNodePosition(*destination);
                bool visitedEdge = node.visited && destination->visited;
                bool availableEdge = canVisit(node) && destination->floor == node.floor + 1;
                DrawLineEx(from, to, MAP_LINE_WIDTH, visitedEdge ? GOLD : availableEdge ? SKYBLUE : DARKGRAY);
            }
        }

        for (int floor = 1; floor <= MAP_BOSS_FLOOR; ++floor) {
            float y = SCREEN_H - MAP_TOP - (floor - 1) * MAP_FLOOR_GAP;
            DrawText(TextFormat("%d", floor), MAP_FLOOR_LABEL_X, static_cast<int>(y - MAP_FLOOR_X_OFFSET), MAP_FLOOR_FONT_SIZE, GRAY);
        }
        for (const auto& node : game.map.nodes) {
            Vector2 position = mapNodePosition(node);
            bool active = canVisit(node);
            Color color = node.visited ? GOLD : active ? SKYBLUE : DARKGRAY;
            DrawCircleV(position, MAP_NODE_RADIUS, color);
            DrawCircleLines(static_cast<int>(position.x), static_cast<int>(position.y), MAP_NODE_RADIUS, WHITE);
            const char* label = mapNodeLabel(node.type);
            DrawText(label, static_cast<int>(position.x) - MAP_LABEL_OFFSET_X,
                     static_cast<int>(position.y) - MAP_LABEL_OFFSET_Y, MAP_NODE_LABEL_SIZE, BLACK);
        }
        const MapNode* current = game.map.find(game.map.currentNode);
        if (current) DrawText(TextFormat("Current floor: %d", current->floor), MAP_STATUS_X, MAP_STATUS_Y, MAP_STATUS_FONT_SIZE, WHITE);
        else DrawText("Choose a floor 1 fight", MAP_STATUS_X, MAP_STATUS_Y, MAP_STATUS_FONT_SIZE, WHITE);
    }
};
