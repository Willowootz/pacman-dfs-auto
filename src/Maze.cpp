#include "Maze.h"

#include "Common.h"

#include <fstream>
#include <queue>
#include <stdexcept>

Maze::Maze(const std::string& filename)
{
    std::ifstream fin(filename);
    if (!fin)
    {
        throw std::runtime_error("Maze: cannot open " + filename);
    }

    std::string line;
    while (std::getline(fin, line))
    {
        // Strip a trailing carriage-return if the file came from Windows.
        if (!line.empty() && line.back() == '\r')
        {
            line.pop_back();
        }
        if (!line.empty())
        {
            grid.push_back(line);
        }
    }

    rows = static_cast<int>(grid.size());
    cols = rows > 0 ? static_cast<int>(grid[0].size()) : 0;

    if (rows == 0 || cols == 0)
    {
        throw std::runtime_error("Maze: empty file " + filename);
    }

    for (const auto& row : grid)
    {
        if (static_cast<int>(row.size()) != cols)
        {
            throw std::runtime_error(
                "Maze: rows have inconsistent widths in " + filename);
        }
    }

    // Walk the grid once to count pellets, capture spawns, and convert
    // 'P' / 'G' markers into plain empty tiles so the rest of the code
    // doesn't have to special-case them.
    bool foundPacMan = false;
    for (int r = 0; r < rows; r++)
    {
        for (int c = 0; c < cols; c++)
        {
            char ch = grid[r][c];
            if (ch == '.' || ch == 'o')
            {
                pelletCount++;
            }
            else if (ch == 'P')
            {
                pacSpawnRow = r;
                pacSpawnCol = c;
                foundPacMan = true;
                grid[r][c] = ' ';
            }
            else if (ch == 'G')
            {
                ghostSpawns.emplace_back(r, c);
                grid[r][c] = ' ';
            }
        }
    }

    if (!foundPacMan)
    {
        throw std::runtime_error("Maze: no Pac-Man spawn 'P' in " + filename);
    }
    if (ghostSpawns.empty())
    {
        throw std::runtime_error("Maze: no ghost spawn 'G' in " + filename);
    }
}

bool Maze::isWall(int row, int col) const
{
    if (row < 0 || row >= rows || col < 0 || col >= cols)
    {
        return true;  // out-of-bounds counts as wall
    }
    return grid[row][col] == '#';
}

bool Maze::isWalkable(int row, int col) const
{
    return !isWall(row, col);
}

bool Maze::isPellet(int row, int col) const
{
    return at(row, col) == '.';
}

bool Maze::isPowerPellet(int row, int col) const
{
    return at(row, col) == 'o';
}

char Maze::at(int row, int col) const
{
    if (row < 0 || row >= rows || col < 0 || col >= cols)
    {
        return '#';
    }
    return grid[row][col];
}

int Maze::eatPellet(int row, int col)
{
    if (row < 0 || row >= rows || col < 0 || col >= cols)
    {
        return 0;
    }
    char& ch = grid[row][col];
    if (ch == '.')
    {
        ch = ' ';
        pelletCount--;
        return 1;
    }
    if (ch == 'o')
    {
        ch = ' ';
        pelletCount--;
        return 2;
    }
    return 0;
}

void Maze::neighborsInOrder(int nodeId, int out[4]) const
{
    int r, c;
    nodeToCell(nodeId, r, c);
    for (int d = 0; d < 4; d++)
    {
        int nr = r + common::DR[d];
        int nc = c + common::DC[d];
        out[d] = isWalkable(nr, nc) ? cellToNode(nr, nc) : -1;
    }
}

int Maze::firstPelletNode() const
{
    for (int r = 0; r < rows; r++)
    {
        for (int c = 0; c < cols; c++)
        {
            char ch = grid[r][c];
            if (ch == '.' || ch == 'o')
            {
                return cellToNode(r, c);
            }
        }
    }
    return -1;
}

bool Maze::verifyConnectivity(int& unreachableOut) const
{
    // BFS flood from Pac-Man's spawn; count walkable cells we miss.
    std::vector<bool> visited(numNodes(), false);
    std::queue<int> q;
    int startNode = cellToNode(pacSpawnRow, pacSpawnCol);
    q.push(startNode);
    visited[startNode] = true;

    while (!q.empty())
    {
        int u = q.front();
        q.pop();
        int neighbors[4];
        neighborsInOrder(u, neighbors);
        for (int d = 0; d < 4; d++)
        {
            int v = neighbors[d];
            if (v != -1 && !visited[v])
            {
                visited[v] = true;
                q.push(v);
            }
        }
    }

    int missed = 0;
    for (int r = 0; r < rows; r++)
    {
        for (int c = 0; c < cols; c++)
        {
            if (isWalkable(r, c) && !visited[cellToNode(r, c)])
            {
                missed++;
            }
        }
    }
    unreachableOut = missed;
    return missed == 0;
}
