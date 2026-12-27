#pragma once
// A scene updates and draws itself. Scenes sit in a stack:
// push() opens one on top, pop() closes it and returns to the one below.
#include "raylib.h"
#include <memory>
#include <vector>

class Scenes;

struct Scene {
    virtual ~Scene() = default;
    virtual void update(Scenes& scenes) = 0;
    virtual void draw() const = 0;
    virtual void resume() {}           // the scene above was closed
};

class Scenes {
    std::vector<std::unique_ptr<Scene>> stack;
    std::unique_ptr<Scene> next;
    bool popping = false;
public:
    void push(std::unique_ptr<Scene> scene) { next = std::move(scene); }
    void pop() { popping = true; }

    // changes happen after update(), so a scene never deletes itself mid-call
    void apply() {
        if (popping) {
            stack.pop_back();
            popping = false;
            if (!stack.empty()) stack.back()->resume();
        }
        if (next) stack.push_back(std::move(next));
    }
    void update() { if (!stack.empty()) stack.back()->update(*this); apply(); }
    void draw() const { if (!stack.empty()) stack.back()->draw(); }
};

// a clickable button, shared by any scene
inline void drawButton(Rectangle r, const char* text, Color color) {
    bool hover = CheckCollisionPointRec(GetMousePosition(), r);
    DrawRectangleRec(r, hover ? ColorBrightness(color, 0.2f) : color);
    DrawText(text, (int)(r.x + (r.width - MeasureText(text, 30)) / 2), (int)(r.y + (r.height - 30) / 2), 30, WHITE);
}
inline bool clicked(Rectangle r) {
    return IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(GetMousePosition(), r);
}
