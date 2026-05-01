#pragma once

#include <string>
#include <utility>
#include <vector>

// Maze: stores the 2-D grid AND exposes a graph view used by the DFS pathfinder.
//
// Tile alphabet (in maze.txt):
//   '#'  wall
//   '.'  pellet (10 pts)
//   'o'  power pellet (50 pts, frightens ghosts)
//   ' '  empty walkable
//   'P'  Pac-Man spawn (treated as empty after load)
//   'G'  ghost spawn  (treated as empty after load)
//
// Graph view: every walkable cell is a node with id = row * cols + col.
// Edges go to the (up to four) walkable 4-neighbours in fixed direction
// order Up, Right, Down, Left.  The fixed order is what makes DFS paths
// deterministic from one run to the next.
class Maze
{
public:
    explicit Maze(const std::string& filename);

    int getRows() const { return rows; }
    int getCols() const { return cols; }

    bool isWall(int row, int col) const;
    bool isWalkable(int row, int col) const;
    bool isPellet(int row, int col) const;
    bool isPowerPellet(int row, int col) const;
    char at(int row, int col) const;

    // Returns 0 if nothing was eaten, 1 for a normal pellet, 2 for a power pellet.
    int eatPellet(int row, int col);

    int pelletsRemaining() const { return pelletCount; }

    void getPacManSpawn(int& row, int& col) const
    {
        row = pacSpawnRow;
        col = pacSpawnCol;
    }

    int getGhostSpawnCount() const { return static_cast<int>(ghostSpawns.size()); }

    void getGhostSpawn(int idx, int& row, int& col) const
    {
        row = ghostSpawns[idx].first;
        col = ghostSpawns[idx].second;
    }

    // Graph helpers.
    int  numNodes() const            { return rows * cols; }
    int  cellToNode(int r, int c) const { return r * cols + c; }
    void nodeToCell(int n, int& r, int& c) const
    {
        r = n / cols;
        c = n % cols;
    }

    // Fills out[0..3] with the node ids of walkable neighbours in
    // {Up, Right, Down, Left} order.  Non-walkable directions get -1.
    // The fixed direction order is the source of DFS determinism.
    void neighborsInOrder(int nodeId, int out[4]) const;

    // Returns the node id of the first remaining pellet in row-major order,
    // or -1 if none remain.  Used by the autopilot to pick a goal with a
    // deterministic tie-break.
    int firstPelletNode() const;

    // Diagnostic: BFS-flood from Pac-Man spawn and report any unreachable
    // walkable cells.  Used by Game::loadAndVerify at startup to catch
    // bad maze edits early.
    bool verifyConnectivity(int& unreachableOut) const;

private:
    std::vector<std::string> grid;
    int rows = 0;
    int cols = 0;
    int pelletCount = 0;
    int pacSpawnRow = -1;
    int pacSpawnCol = -1;
    std::vector<std::pair<int, int>> ghostSpawns;
};
