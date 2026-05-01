#include "Ghost.h"

#include "Common.h"
#include "Maze.h"

#include <cstdlib>
#include <queue>
#include <utility>
#include <vector>

// Local helper: BFS from (startRow,startCol) to (goalRow,goalCol).  Returns
// the (dr,dc) step direction Pac-Man-Eaten-Ghost should take next, or
// (0,0) if start == goal or no path exists.  We need shortest-path here
// (not the DFS-style "any path") because greedy Manhattan can deadlock
// in 2-cell oscillations around tight maze geometry.
static std::pair<int, int> bfsNextStep(const Maze& maze,
                                       int startRow, int startCol,
                                       int goalRow,  int goalCol)
{
    if (startRow == goalRow && startCol == goalCol)
    {
        return {0, 0};
    }
    const int N = maze.numNodes();
    std::vector<int>  parent(N, -1);
    std::vector<bool> visited(N, false);
    std::queue<int>   q;

    const int start = maze.cellToNode(startRow, startCol);
    const int goal  = maze.cellToNode(goalRow,  goalCol);
    visited[start] = true;
    q.push(start);

    bool found = false;
    while (!q.empty())
    {
        int u = q.front();
        q.pop();
        if (u == goal)
        {
            found = true;
            break;
        }
        int nbrs[4];
        maze.neighborsInOrder(u, nbrs);
        for (int d = 0; d < 4; d++)
        {
            int v = nbrs[d];
            if (v != -1 && !visited[v])
            {
                visited[v] = true;
                parent[v]  = u;
                q.push(v);
            }
        }
    }
    if (!found)
    {
        return {0, 0};
    }

    // Walk parent[] back to find the cell that's *adjacent* to start.
    int cur  = goal;
    int prev = -1;
    while (cur != start)
    {
        prev = cur;
        cur  = parent[cur];
    }
    int pr, pc;
    maze.nodeToCell(prev, pr, pc);
    return {pr - startRow, pc - startCol};
}

Ghost::Ghost(int row, int col, unsigned seed)
    : Entity(row, col, common::GHOST_NORMAL_SPEED),
      spawnRow(row), spawnCol(col), rng(seed)
{
}

void Ghost::setFrightened()
{
    if (state == State::Eaten)
    {
        return;  // a freshly-eaten ghost stays in Eaten until it respawns
    }
    state = State::Frightened;
    applySpeedForState();

    // Frightened ghosts also reverse heading on entering the state -- a
    // small rule-of-thumb that gives the player a moment of breathing room.
    // We swap "from" / "to" cells and flip `progress` so the visual position
    // doesn't snap; the ghost just smoothly turns around.
    if (isMoving)
    {
        row += dirRow;
        col += dirCol;
        progress = 1.0f - progress;
    }
    dirRow = -dirRow;
    dirCol = -dirCol;
}

void Ghost::becomeEaten()
{
    state = State::Eaten;
    applySpeedForState();
}

void Ghost::endFrightenedState()
{
    if (state == State::Frightened)
    {
        state = State::Normal;
        applySpeedForState();
    }
}

void Ghost::resetTo(int r, int c)
{
    teleportTo(r, c);
    state = State::Normal;
    applySpeedForState();
}

void Ghost::tickStateTimers(float /*dt*/)
{
    // Eaten -> Normal happens when the eyes reach the spawn cell.
    if (state == State::Eaten && row == spawnRow && col == spawnCol && !isMoving)
    {
        state = State::Normal;
        applySpeedForState();
    }
}

void Ghost::applySpeedForState()
{
    switch (state)
    {
    case State::Normal:     setSpeed(common::GHOST_NORMAL_SPEED); break;
    case State::Frightened: setSpeed(common::GHOST_FRIGHTENED_SPEED); break;
    case State::Eaten:      setSpeed(common::GHOST_EATEN_SPEED); break;
    }
}

void Ghost::decideNewDirection(const Maze& maze)
{
    // Promote an Eaten ghost back to Normal as soon as its eyes return to
    // the spawn cell.  Done here (rather than in tickStateTimers) so the
    // very next direction decision uses the Normal branch's random AI
    // instead of choosing a Manhattan-greedy step on top of the spawn.
    if (state == State::Eaten && row == spawnRow && col == spawnCol)
    {
        state = State::Normal;
        applySpeedForState();
    }

    // Eaten ghosts (eyes) take the BFS shortest-path step back to spawn.
    // They ignore the no-reverse rule -- they're effectively a separate
    // entity until they re-spawn.
    if (state == State::Eaten)
    {
        auto step = bfsNextStep(maze, row, col, spawnRow, spawnCol);
        if (step.first == 0 && step.second == 0)
        {
            isMoving = false;
            return;
        }
        dirRow   = step.first;
        dirCol   = step.second;
        isMoving = true;
        return;
    }

    // Normal / Frightened: random valid direction, no reverse if avoidable.
    std::vector<std::pair<int, int>> options;
    int reverseR = -dirRow;
    int reverseC = -dirCol;

    for (int d = 0; d < 4; d++)
    {
        int dr = common::DR[d];
        int dc = common::DC[d];
        if (dr == reverseR && dc == reverseC)
        {
            continue;  // skip exact reverse
        }
        if (canMove(dr, dc, maze))
        {
            options.emplace_back(dr, dc);
        }
    }

    if (options.empty())
    {
        // Dead end -- reversing is the only legal move.
        if (canMove(reverseR, reverseC, maze))
        {
            dirRow = reverseR;
            dirCol = reverseC;
            isMoving = true;
        }
        else
        {
            isMoving = false;
        }
        return;
    }

    std::uniform_int_distribution<size_t> dist(0, options.size() - 1);
    auto pick = options[dist(rng)];
    dirRow = pick.first;
    dirCol = pick.second;
    isMoving = true;
}
