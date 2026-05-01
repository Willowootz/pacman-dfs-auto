#pragma once

#include "Entity.h"

#include <vector>

// Pac-Man: the player-controlled (or autopilot-controlled) entity.
//
// Manual mode: the user buffers a desired direction with the arrow keys
// (or WASD).  At the next cell snap PacMan tries the buffered direction
// first; if that's blocked by a wall it continues whatever direction it
// was already going.  This is the standard arcade feel.
//
// Autopilot mode (toggle with 'A'): PacMan asks Pathfinder::dfsPath for
// a path from its current cell to the row-major-first remaining pellet,
// then walks the returned cells one step at a time.  When the path is
// exhausted (goal eaten or stale), it recomputes.  Autopilot ignores
// keyboard input until the user toggles it off.
class PacMan : public Entity
{
public:
    PacMan(int row, int col);

    // Player input -- only relevant outside autopilot mode.
    void setDesiredDirection(int dr, int dc);

    // Autopilot toggle.  Recomputes the DFS path immediately when turning on.
    void setAutopilot(bool on, const Maze& maze);
    bool isAutopilot() const { return autopilotEnabled; }

    int getScore()       const { return score; }
    bool consumePowerEatenFlag()
    {
        bool v = powerEatenFlag;
        powerEatenFlag = false;
        return v;
    }

    void addScore(int delta) { score += delta; }

    // For the autopilot HUD overlay -- the cells the planner currently
    // intends to walk, drawn as faint dots.  Empty if autopilot is off.
    const std::vector<int>& getPlannedPath() const { return plannedPath; }
    int getPlannedPathIndex() const { return pathIndex; }

    // Reset on restart.
    void resetTo(int row, int col);

protected:
    void decideNewDirection(const Maze& maze) override;
    void onArrival(Maze& maze) override;

private:
    void recomputePath(const Maze& maze);

    int  wantDirRow      = 0;
    int  wantDirCol      = 0;
    int  score           = 0;
    bool powerEatenFlag  = false;

    bool             autopilotEnabled = false;
    std::vector<int> plannedPath;
    int              pathIndex = 0;
};
