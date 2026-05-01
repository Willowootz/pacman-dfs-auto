#pragma once

#include <vector>

class Maze;

// Static helper: graph-search Depth-First Search over the maze.
//
// Implementation choices (see Pathfinder.cpp for full discussion):
//   * explicit std::stack<> rather than recursion -- avoids any chance
//     of blowing the call-stack on a large maze, and matches the
//     "graph search using either an explicit stack or recursion with
//     a visited set" wording in the assignment.
//   * mark visited at POP time (not push), so the parent[] table records
//     the FIRST time the node was discovered along the chosen DFS branch.
//   * neighbours examined in fixed Up/Right/Down/Left order, and pushed
//     in REVERSE order so Up is the next thing popped.  That fixed order
//     is what makes the autopilot deterministic across runs.
class Pathfinder
{
public:
    // Returns the sequence of node ids from `start` to `goal`, inclusive.
    // Empty vector if no path exists.  If start == goal, returns {start}.
    static std::vector<int> dfsPath(const Maze& maze, int start, int goal);
};
