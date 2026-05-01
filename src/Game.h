#pragma once

#include "Ghost.h"
#include "Maze.h"
#include "PacMan.h"

#include <string>
#include <vector>

// Brief floating "+200" text shown when Pac-Man eats a frightened ghost.
// The popup rises and fades over its lifetime (~0.8 s).
struct ScorePopup
{
    float x;     // pixel position (centre of the text)
    float y;
    int   value;
    float age;   // 0 = just spawned, 1 = expired and ready to remove
};

// Game: top-level orchestrator.  Owns the maze, the player, and the ghosts;
// runs the main loop; handles input, state transitions (Ready / Playing /
// Paused / Won / Lost), pellet scoring, frightened-state timer, ghost
// collisions, and all rendering.
class Game
{
public:
    explicit Game(const std::string& mazePath);

    // Opens the raylib window, runs the loop, and closes the window on exit.
    void run();

private:
    enum class State { Ready, Playing, Paused, Won, Lost };

    void initializeEntities();
    void resetGame();

    void handleInput();
    void update(float dt);

    void draw();
    void drawMaze();
    void drawAutopilotPath();
    void drawPacMan();
    void drawGhost(const Ghost& g, int idx);
    void drawHUD();
    void drawOverlay();

    std::string             mazePath;
    Maze                    maze;
    PacMan                  pacman;
    std::vector<Ghost>      ghosts;
    std::vector<ScorePopup> popups;
    State                   state           = State::Ready;
    float                   frightenedTimer = 0.0f;
};
