#pragma once
#include "game.cpp"
#include "scene.cpp"

constexpr int EVENT_CARD_X = 500;
constexpr int EVENT_CARD_Y = 270;
constexpr int EVENT_CARD_W = 920;
constexpr int EVENT_CARD_H = 145;
constexpr int EVENT_CARD_GAP = 28;

class EventScene : public Scene {
    Game& game;
    const EventDefinition& event;
    bool finished = false;

    bool canTake(const EventChoice& choice) const {
        return choice.moneyDelta >= 0 || game.money >= -choice.moneyDelta;
    }
    void applyChoice(const EventChoice& choice, Scenes& scenes) {
        int hpDelta = choice.hpDelta;
        int moneyDelta = choice.moneyDelta;
        if (!choice.gamble.empty()) {
            int totalWeight = 0;
            for (const EventOutcome& outcome : choice.gamble) totalWeight += outcome.weight;
            std::uniform_int_distribution<int> roll(1, totalWeight);
            int result = roll(game.rng);
            for (const EventOutcome& outcome : choice.gamble) {
                result -= outcome.weight;
                if (result <= 0) { hpDelta += outcome.hpDelta; moneyDelta += outcome.moneyDelta; break; }
            }
        }
        if (hpDelta < 0) game.damagePlayer(-hpDelta);
        else game.hp += hpDelta;
        game.money = std::max(0, game.money + moneyDelta);
        if (!choice.itemId.empty()) game.grantItem(game.itemData.get(choice.itemId));
        if (game.hp <= 0) {
            game.newRun(CLASSIC_DECK);
            scenes.pop();
            return;
        }
        if (choice.fight) {
            finished = true;
            scenes.push(std::make_unique<BoardScene>(game));
        } else scenes.pop();
    }
public:
    explicit EventScene(Game& game) : game(game), event(game.eventData.choose(game.rng, game.relics)) {}
    void update(Scenes& scenes) override {
        if (finished) { scenes.pop(); return; }
        for (size_t i = 0; i < event.choices.size(); ++i) {
            Rectangle card{static_cast<float>(EVENT_CARD_X), static_cast<float>(EVENT_CARD_Y + i * (EVENT_CARD_H + EVENT_CARD_GAP)),
                           static_cast<float>(EVENT_CARD_W), static_cast<float>(EVENT_CARD_H)};
            if (canTake(event.choices[i]) && clicked(card)) { applyChoice(event.choices[i], scenes); return; }
        }
        if (IsKeyPressed(KEY_ESCAPE) || clicked({760, 920, 400, 60})) scenes.pop();
    }
    void draw() const override {
        DrawText(event.title.c_str(), 500, 70, 42, WHITE);
        DrawText(TextFormat("HP: %d    Money: $%d", game.hp, game.money), 500, 130, 25, YELLOW);
        for (size_t i = 0; i < event.choices.size(); ++i) {
            const EventChoice& choice = event.choices[i];
            Rectangle card{static_cast<float>(EVENT_CARD_X), static_cast<float>(EVENT_CARD_Y + i * (EVENT_CARD_H + EVENT_CARD_GAP)),
                           static_cast<float>(EVENT_CARD_W), static_cast<float>(EVENT_CARD_H)};
            bool affordable = canTake(choice);
            DrawRectangleRec(card, affordable ? DARKBLUE : DARKGRAY);
            DrawRectangleLinesEx(card, 2, affordable ? WHITE : GRAY);
            DrawText(choice.text.c_str(), static_cast<int>(card.x + 22), static_cast<int>(card.y + 16), 28, affordable ? WHITE : GRAY);
            DrawText(choice.description.c_str(), static_cast<int>(card.x + 22), static_cast<int>(card.y + 62), 20, LIGHTGRAY);
            std::string trade;
            if (choice.hpDelta) trade += TextFormat("HP %s%d", choice.hpDelta > 0 ? "+" : "", choice.hpDelta);
            if (choice.moneyDelta) {
                if (!trade.empty()) trade += "    ";
                trade += TextFormat("Money %s$%d", choice.moneyDelta > 0 ? "+" : "-", std::abs(choice.moneyDelta));
            }
            if (!choice.itemId.empty()) {
                if (!trade.empty()) trade += "    ";
                trade += choice.itemId;
            }
            if (choice.fight) trade += "    Fight";
            if (!trade.empty()) DrawText(trade.c_str(), static_cast<int>(card.x + 22), static_cast<int>(card.y + 105), 18, YELLOW);
        }
        drawButton({760, 920, 400, 60}, "Leave", DARKGRAY);
    }
};
