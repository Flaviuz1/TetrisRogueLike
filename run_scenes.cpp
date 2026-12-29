#pragma once
#include "save_game.cpp"
#include "scene.cpp"

constexpr Rectangle MENU_NEW_RUN{680, 440, 560, 80};
constexpr Rectangle MENU_CONTINUE{680, 540, 560, 80};
constexpr Rectangle MENU_ASCENSION_DOWN{680, 650, 90, 60};
constexpr Rectangle MENU_ASCENSION_UP{1150, 650, 90, 60};
constexpr Rectangle MENU_SETTINGS{680, 750, 560, 70};
constexpr Rectangle MENU_EXIT{680, 840, 560, 70};
constexpr Rectangle PAUSE_RESUME{710, 420, 500, 70};
constexpr Rectangle PAUSE_SETTINGS{710, 510, 500, 70};
constexpr Rectangle PAUSE_MENU{710, 600, 500, 70};
constexpr Rectangle SETTINGS_VOLUME_DOWN{660, 350, 80, 60};
constexpr Rectangle SETTINGS_VOLUME_UP{1180, 350, 80, 60};
constexpr Rectangle SETTINGS_SPEED_DOWN{660, 470, 80, 60};
constexpr Rectangle SETTINGS_SPEED_UP{1180, 470, 80, 60};
constexpr Rectangle SETTINGS_FULLSCREEN{660, 590, 600, 60};
constexpr Rectangle SETTINGS_BACK{760, 760, 400, 70};

struct GameSettings {
    int volume = 70;
    int animationSpeed = 100;
    bool fullscreen = false;
};
inline GameSettings& gameSettings() { static GameSettings settings; return settings; }
inline void drawPanel() {
    DrawRectangle(0, 0, SCREEN_W, SCREEN_H, BLACK);
    DrawRectangle(480, 170, 960, 760, DARKGRAY);
    DrawRectangleLinesEx({480,170,960,760}, 3, WHITE);
}

class SettingsScene : public Scene {
public:
    void update(Scenes& scenes) override {
        GameSettings& settings = gameSettings();
        if (clicked(SETTINGS_VOLUME_DOWN)) settings.volume = std::max(0, settings.volume - 10);
        if (clicked(SETTINGS_VOLUME_UP)) settings.volume = std::min(100, settings.volume + 10);
        if (clicked(SETTINGS_SPEED_DOWN)) settings.animationSpeed = std::max(25, settings.animationSpeed - 25);
        if (clicked(SETTINGS_SPEED_UP)) settings.animationSpeed = std::min(200, settings.animationSpeed + 25);
        animationSpeedMultiplier() = settings.animationSpeed / 100.0f;
        SetMasterVolume(settings.volume / 100.0f);
        if (clicked(SETTINGS_FULLSCREEN)) { ToggleBorderlessWindowed(); settings.fullscreen = !settings.fullscreen; }
        if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_ENTER) || clicked(SETTINGS_BACK)) scenes.pop();
    }
    void draw() const override {
        drawPanel();
        const GameSettings& settings = gameSettings();
        DrawText("Settings", 850, 220, 48, WHITE);
        DrawText(TextFormat("Volume: %d%%", settings.volume), 820, 360, 32, WHITE);
        drawButton(SETTINGS_VOLUME_DOWN, "-", GRAY); drawButton(SETTINGS_VOLUME_UP, "+", GRAY);
        DrawText(TextFormat("Animation speed: %d%%", settings.animationSpeed), 740, 480, 32, WHITE);
        drawButton(SETTINGS_SPEED_DOWN, "-", GRAY); drawButton(SETTINGS_SPEED_UP, "+", GRAY);
        drawButton(SETTINGS_FULLSCREEN, settings.fullscreen ? "Fullscreen: on" : "Fullscreen: off", GRAY);
        drawButton(SETTINGS_BACK, "Back", DARKGRAY);
    }
};

class MenuScene : public Scene {
    Game& game;
    int selectedAscension = 0;
    int unlocked = 0;
    bool canContinue = false;
public:
    explicit MenuScene(Game& game) : game(game), unlocked(unlockedAscension()) {
        std::ifstream saved(RUN_SAVE_PATH);
        canContinue = static_cast<bool>(saved);
    }
    void update(Scenes& scenes) override {
        if (clicked(MENU_ASCENSION_DOWN)) selectedAscension = std::max(0, selectedAscension - 1);
        if (clicked(MENU_ASCENSION_UP)) selectedAscension = std::min(unlocked, selectedAscension + 1);
        if (clicked(MENU_NEW_RUN)) {
            game.ascension = selectedAscension;
            game.newRun(CLASSIC_DECK);
            scenes.push(std::make_unique<MapScene>(game, false));
            return;
        }
        if (canContinue && clicked(MENU_CONTINUE)) {
            int pendingNode = -1;
            if (loadRun(game, pendingNode)) scenes.push(std::make_unique<MapScene>(game, false, pendingNode));
            return;
        }
        if (clicked(MENU_SETTINGS)) scenes.push(std::make_unique<SettingsScene>());
        if (clicked(MENU_EXIT)) exitRequested() = true;
    }
    void draw() const override {
        drawPanel();
        DrawText("TETRIS ROGUELIKE", 695, 260, 56, WHITE);
        DrawText(TextFormat("Ascension %d / %d", selectedAscension, unlocked), 805, 660, 36, WHITE);
        drawButton(MENU_ASCENSION_DOWN, "-", GRAY); drawButton(MENU_ASCENSION_UP, "+", GRAY);
        drawButton(MENU_NEW_RUN, "New run", GRAY);
        drawButton(MENU_CONTINUE, "Continue", canContinue ? GRAY : DARKGRAY);
        drawButton(MENU_SETTINGS, "Settings", DARKGRAY);
        drawButton(MENU_EXIT, "Exit", DARKGRAY);
    }
};

class PauseScene : public Scene {
    Game& game;
public:
    explicit PauseScene(Game& game) : game(game) {}
    void update(Scenes& scenes) override {
        if (IsKeyPressed(KEY_ESCAPE) || clicked(PAUSE_RESUME)) { scenes.pop(); return; }
        if (clicked(PAUSE_SETTINGS)) scenes.push(std::make_unique<SettingsScene>());
        if (clicked(PAUSE_MENU)) { scenes.pop(); scenes.push(std::make_unique<MenuScene>(game)); }
    }
    void draw() const override {
        drawPanel(); DrawText("Paused", 870, 280, 48, WHITE);
        drawButton(PAUSE_RESUME, "Resume", GRAY);
        drawButton(PAUSE_SETTINGS, "Settings", GRAY);
        drawButton(PAUSE_MENU, "Main menu", DARKGRAY);
    }
};

class RunSummaryScene : public Scene {
    Game& game;
    int ascension;
    int hp;
    int money;
    int relicCount;
    bool won;
public:
    explicit RunSummaryScene(Game& game, bool won)
        : game(game), ascension(game.ascension), hp(game.hp), money(game.money), relicCount(static_cast<int>(game.relics.size())), won(won) {}
    void update(Scenes& scenes) override {
        if (IsKeyPressed(KEY_ENTER) || clicked(RESULT_BUTTON)) {
            scenes.pop();
            scenes.push(std::make_unique<MenuScene>(game));
        }
    }
    void draw() const override {
        drawPanel();
        DrawText(won ? "Run complete" : "Run ended", 820, 300, 52, WHITE);
        DrawText(TextFormat("Ascension %d   HP %d   Money $%d   Relics %d", ascension, hp, money, relicCount), 610, 430, 30, WHITE);
        drawButton(RESULT_BUTTON, "Main menu", GRAY);
    }
};

inline std::unique_ptr<Scene> createPauseScene(Game& game) { return std::make_unique<PauseScene>(game); }
inline std::unique_ptr<Scene> createRunSummaryScene(Game& game, bool won) {
    return std::make_unique<RunSummaryScene>(game, won);
}
