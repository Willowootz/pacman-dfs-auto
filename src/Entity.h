#pragma once

class Maze;

// Entity: shared movement model for Pac-Man and the ghosts.
//
// The grid is the source of truth.  An entity always "lives" at integer
// (row, col).  When it's mid-step toward an adjacent cell, `progress`
// in [0, 1) interpolates the draw position.  When `progress` reaches 1,
// the entity snaps to the destination cell and immediately decides what
// to do next (continue, turn, stop, etc.).
//
// The decideNewDirection() / onArrival() pair is the only thing a
// subclass needs to override -- everything else (timing, animation hook,
// wall-collision check) stays in the base class.
class Entity
{
public:
    Entity(int row, int col, float speed);
    virtual ~Entity() = default;

    // Rule of five, all defaulted.  We declare them explicitly because
    // the user-defined virtual destructor above otherwise suppresses the
    // implicit move ops on some compilers, and Game::resetGame() needs
    // to assign fresh PacMan / Ghost objects in place.
    Entity(const Entity&)               = default;
    Entity(Entity&&) noexcept            = default;
    Entity& operator=(const Entity&)    = default;
    Entity& operator=(Entity&&) noexcept = default;

    int  getRow() const { return row; }
    int  getCol() const { return col; }
    int  getDirRow() const { return dirRow; }
    int  getDirCol() const { return dirCol; }
    bool moving()   const { return isMoving; }

    // Sub-cell pixel position (centre of entity), measured from the
    // top-left of the maze drawing area.  Game adds the HUD offset.
    float getDrawX(int cellSize) const;
    float getDrawY(int cellSize) const;

    void setSpeed(float s) { speed = s; }
    float getSpeed() const { return speed; }

    // Reset position + state to (row, col).  Used on restart / respawn.
    void teleportTo(int row, int col);

    // Advance the entity by `dt` seconds.  May cross multiple cells in a
    // single call if dt is large, calling onArrival() at each crossing.
    void update(float dt, Maze& maze);

protected:
    // Subclass hooks.

    // Called whenever we need a new heading: at startup, when stopped,
    // and after every cell snap.  Must set dirRow/dirCol and isMoving.
    virtual void decideNewDirection(const Maze& maze) = 0;

    // Called immediately after we land on a new (row, col).  Default is
    // a no-op; PacMan eats pellets here.
    virtual void onArrival(Maze& /*maze*/) {}

    bool canMove(int dr, int dc, const Maze& maze) const;

    int   row;
    int   col;
    int   dirRow   = 0;
    int   dirCol   = 0;
    float progress = 0.0f;
    float speed;        // cells per second
    bool  isMoving = false;
};
