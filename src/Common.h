#pragma once

// Shared constants used across the game.
// Centralising them here keeps tuning easy and avoids "magic numbers".

namespace common
{

// Direction encoding.  The four-way grid order is fixed as Up, Right, Down, Left.
// The DFS pathfinder uses this exact order to guarantee deterministic paths.
constexpr int DIR_UP    = 0;
constexpr int DIR_RIGHT = 1;
constexpr int DIR_DOWN  = 2;
constexpr int DIR_LEFT  = 3;
constexpr int DIR_NONE  = -1;

constexpr int DR[4] = {-1,  0,  1,  0};
constexpr int DC[4] = { 0,  1,  0, -1};

// Visual tuning.
constexpr int CELL_SIZE  = 40;   // pixels per maze cell  (window: 19*40 = 760 wide, 23*40 + HUD = 980 tall)
constexpr int HUD_HEIGHT = 60;   // pixels at top for score / status text

// Movement speed in cells-per-second.
// Pac-Man slightly faster than a normal ghost so the player can outrun.
constexpr float PACMAN_SPEED            = 7.0f;
constexpr float GHOST_NORMAL_SPEED      = 6.0f;
constexpr float GHOST_FRIGHTENED_SPEED  = 3.5f;
constexpr float GHOST_EATEN_SPEED       = 10.0f;  // eyes return fast

// Power pellet effect duration (seconds).
constexpr float FRIGHTENED_DURATION = 6.0f;

// Scoring.
constexpr int SCORE_PELLET       = 10;
constexpr int SCORE_POWER_PELLET = 50;
constexpr int SCORE_GHOST        = 200;

}  // namespace common
