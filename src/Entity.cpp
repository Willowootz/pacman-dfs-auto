#include "Entity.h"

#include "Common.h"
#include "Maze.h"

Entity::Entity(int row_, int col_, float speed_)
    : row(row_), col(col_), speed(speed_)
{
}

float Entity::getDrawX(int cellSize) const
{
    float effCol = col + dirCol * progress;
    return effCol * cellSize + cellSize * 0.5f;
}

float Entity::getDrawY(int cellSize) const
{
    float effRow = row + dirRow * progress;
    return effRow * cellSize + cellSize * 0.5f;
}

void Entity::teleportTo(int r, int c)
{
    row = r;
    col = c;
    dirRow = 0;
    dirCol = 0;
    progress = 0.0f;
    isMoving = false;
}

bool Entity::canMove(int dr, int dc, const Maze& maze) const
{
    if (dr == 0 && dc == 0)
    {
        return false;
    }
    return maze.isWalkable(row + dr, col + dc);
}

void Entity::update(float dt, Maze& maze)
{
    // If we're standing still, ask the subclass whether it now wants to move.
    if (!isMoving)
    {
        decideNewDirection(maze);
        if (!isMoving)
        {
            return;
        }
    }

    progress += speed * dt;

    // The while-loop handles the rare case where one frame's dt is large
    // enough to cross multiple cells -- each crossing fires onArrival()
    // and gives the subclass a chance to pick a fresh direction.
    while (progress >= 1.0f)
    {
        progress -= 1.0f;
        row += dirRow;
        col += dirCol;
        onArrival(maze);

        decideNewDirection(maze);
        if (!isMoving)
        {
            progress = 0.0f;
            break;
        }
    }
}
