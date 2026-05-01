#pragma once

#include "Entity.h"

#include <random>

// Ghost: rule-based with a touch of randomness.
//
//   Normal     : at every cell snap, pick a random walkable neighbour
//                that is NOT the reverse of the current heading.  This is
//                the simplest behaviour the assignment allows ("random or
//                rule-based"), but the no-reverse rule keeps the ghost
//                from oscillating in straight corridors.
//   Frightened : after Pac-Man eats a power pellet.  Ghost moves slower
//                and is colour-coded blue; if Pac-Man touches it, it
//                transitions to Eaten.
//   Eaten      : just eyes returning to the spawn point at fast speed,
//                where it becomes Normal again.
class Ghost : public Entity
{
public:
    enum class State { Normal, Frightened, Eaten };

    Ghost(int row, int col, unsigned seed);

    State getState() const { return state; }
    void  setFrightened();
    void  becomeEaten();
    void  endFrightenedState();   // called by Game when the power-pellet timer expires
    void  resetTo(int row, int col);

    // Tick the per-state timers (e.g. frightened countdown).  Game::update
    // also cares about the global frightened timer, but the ghost decides
    // its own colour/speed based on its own state.
    void  tickStateTimers(float dt);

    // Spawn cell, used by Eaten -> Normal transition.
    int  getSpawnRow() const { return spawnRow; }
    int  getSpawnCol() const { return spawnCol; }

protected:
    void decideNewDirection(const Maze& maze) override;

private:
    void applySpeedForState();

    State        state    = State::Normal;
    int          spawnRow;
    int          spawnCol;
    std::mt19937 rng;
};
