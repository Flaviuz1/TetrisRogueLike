#pragma once
#include "raylib.h"

constexpr int SCREEN_W = 1920;
constexpr int SCREEN_H = 1080;
constexpr int SIDE_PANEL_W = 400;
constexpr float BOARD_SQUARE = 70;
constexpr float BOARD_CENTER_X = 1160;
constexpr float BOARD_CENTER_Y = 570;
constexpr float HAND_SQUARE = 30;
constexpr float HAND_BASELINE_Y = 1060;
constexpr Rectangle END_TURN_BUTTON{ 70, 900, 260, 70 };
constexpr Rectangle SPLIT_BUTTON{ 70, 800, 260, 65 };
constexpr float HAND_BOARD_GAP = 12;
constexpr float ENEMY_START_X = 480;
constexpr float ENEMY_START_Y = 70;
constexpr float ENEMY_BOX_W = 300;
constexpr float ENEMY_BOX_H = 210;
constexpr float ENEMY_GAP = 80;
constexpr Rectangle RESULT_BUTTON{ 760, 650, 400, 80 };
constexpr Rectangle DECK_VIEW_BUTTON{ 70, 580, 260, 55 };
constexpr int RESULT_TEXT_X = 760;
constexpr int RESULT_TEXT_Y = 420;
constexpr float MAP_LEFT = 500;
constexpr float MAP_COLUMN_GAP = 190;
constexpr float MAP_FLOOR_GAP = 170;
constexpr float MAP_BASE_Y = 997.5f;
constexpr float MAP_VIEW_TOP = 110;
constexpr float MAP_VIEW_BOTTOM = 1030;
constexpr float MAP_VIEW_CENTER = (MAP_VIEW_TOP + MAP_VIEW_BOTTOM) / 2;
constexpr float MAP_SCROLL_SPEED = 90;
constexpr float MAP_NODE_RADIUS = 24;
constexpr float MAP_NODE_OFFSET_SCALE = 0.6f;
constexpr float MAP_NODE_JITTER_MAX = 8.4f;
constexpr int MAP_LEGEND_Y = 30;
constexpr int MAP_FLOOR_LABEL_X = 430;
constexpr int MAP_STATUS_Y = 1030;
constexpr int HEAL_PERCENT = 30;
constexpr int HEAL_BASE_HP = 1000;
