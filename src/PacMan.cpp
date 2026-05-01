#include "PacMan.h"

#include "Common.h"
#include "Maze.h"
#include "Pathfinder.h"

PacMan::PacMan(int row, int col)
    : Entity(row, col, common::PACMAN_SPEED)
{
}

void PacMan::setDesiredDirection(int dr, int dc)
{
    if (autopilotEnabled)
    {
        // Ignore manual input while the planner is driving.
        return;
    }

    // Mid-step reverse: if the player asks for the exact opposite of the
    // current heading while we're between cells, swap the from/to and
    // flip progress.  This gives the responsive "hairpin" feel of the
    // arcade game without waiting until the next intersection.
    if (isMoving && (dr == -dirRow && dc == -dirCol) && (dr != 0 || dc != 0))
    {
        row += dirRow;
        col += dirCol;
        dirRow = dr;
        dirCol = dc;
        progress = 1.0f - progress;
        wantDirRow = 0;
        wantDirCol = 0;
        return;
    }

    wantDirRow = dr;
    wantDirCol = dc;
}

void PacMan::setAutopilot(bool on, const Maze& maze)
{
    if (on == autopilotEnabled)
    {
        return;
    }
    autopilotEnabled = on;
    if (on)
    {
        recomputePath(maze);
    }
    else
    {
        plannedPath.clear();
        pathIndex = 0;
    }
}

void PacMan::resetTo(int r, int c)
{
    teleportTo(r, c);
    wantDirRow = 0;
    wantDirCol = 0;
    plannedPath.clear();
    pathIndex = 0;
    autopilotEnabled = false;
    powerEatenFlag = false;
    // Note: score is preserved across pacman resets within the same game;
    // Game::restart() handles full score reset.
}

void PacMan::recomputePath(const Maze& maze)
{
    int start = maze.cellToNode(row, col);
    int goal  = maze.firstPelletNode();
    if (goal == -1)
    {
        plannedPath.clear();
        pathIndex = 0;
        return;
    }
    plannedPath = Pathfinder::dfsPath(maze, start, goal);
    pathIndex = 1;  // index 0 is the cell we're already standing on
}

void PacMan::decideNewDirection(const Maze& maze)
{
    if (autopilotEnabled)
    {
        // (Re)plan if the path is empty or fully consumed (we ate the goal).
        if (plannedPath.empty() || pathIndex >= static_cast<int>(plannedPath.size()))
        {
            recomputePath(maze);
        }

        if (pathIndex < static_cast<int>(plannedPath.size()))
        {
            int nr, nc;
            maze.nodeToCell(plannedPath[pathIndex], nr, nc);
            wantDirRow = nr - row;
            wantDirCol = nc - col;

            // Stale-path guard: if the planned next cell isn't a 4-neighbour
            // of the cell we're actually standing on (e.g. autopilot was
            // toggled mid-step and we drifted off the plan), force a replan
            // from where we are now.
            int absDr = wantDirRow < 0 ? -wantDirRow : wantDirRow;
            int absDc = wantDirCol < 0 ? -wantDirCol : wantDirCol;
            if (absDr + absDc != 1)
            {
                recomputePath(maze);
                if (pathIndex < static_cast<int>(plannedPath.size()))
                {
                    maze.nodeToCell(plannedPath[pathIndex], nr, nc);
                    wantDirRow = nr - row;
                    wantDirCol = nc - col;
                }
                else
                {
                    wantDirRow = 0;
                    wantDirCol = 0;
                }
            }
        }
        else
        {
            wantDirRow = 0;
            wantDirCol = 0;
        }
    }

    // Try the buffered (or planner-chosen) direction first.
    if (canMove(wantDirRow, wantDirCol, maze))
    {
        dirRow = wantDirRow;
        dirCol = wantDirCol;
        isMoving = true;
        return;
    }

    // Otherwise keep going the way we were going (manual mode only --
    // autopilot only follows its planned cells).
    if (!autopilotEnabled && canMove(dirRow, dirCol, maze))
    {
        isMoving = true;
        return;
    }

    isMoving = false;
}

void PacMan::onArrival(Maze& maze)
{
    int eaten = maze.eatPellet(row, col);
    if (eaten == 1)
    {
        score += common::SCORE_PELLET;
    }
    else if (eaten == 2)
    {
        score += common::SCORE_POWER_PELLET;
        powerEatenFlag = true;
    }

    if (autopilotEnabled)
    {
        pathIndex++;
    }
}
