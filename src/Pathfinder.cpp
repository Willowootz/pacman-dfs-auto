#include "Pathfinder.h"

#include "Maze.h"

#include <algorithm>
#include <stack>
#include <utility>
#include <vector>

std::vector<int> Pathfinder::dfsPath(const Maze& maze, int start, int goal)
{
    const int N = maze.numNodes();
    if (start < 0 || start >= N || goal < 0 || goal >= N)
    {
        return {};
    }
    if (start == goal)
    {
        return {start};
    }

    // visited[v] becomes true the FIRST time v is popped off the stack
    // and processed.  parent[v] then records the node that pushed it.
    // Because the stack is LIFO and we push neighbours in reverse
    // (Left, Down, Right, Up), the order we POP them is Up, Right, Down,
    // Left -- exactly the deterministic order the assignment asks for.
    std::vector<bool> visited(N, false);
    std::vector<int>  parent(N, -1);

    // Stack entries are (node, parent_in_dfs_tree).
    std::stack<std::pair<int, int>> stk;
    stk.emplace(start, -1);

    bool found = false;
    while (!stk.empty())
    {
        auto [u, par] = stk.top();
        stk.pop();

        if (visited[u])
        {
            // Already processed via an earlier (deeper) DFS branch -- skip.
            continue;
        }
        visited[u] = true;
        parent[u]  = par;

        if (u == goal)
        {
            found = true;
            break;
        }

        int nbrs[4];
        maze.neighborsInOrder(u, nbrs);

        // Push in REVERSE so the front of the order pops first.
        for (int d = 3; d >= 0; d--)
        {
            int v = nbrs[d];
            if (v != -1 && !visited[v])
            {
                stk.emplace(v, u);
            }
        }
    }

    if (!found)
    {
        return {};
    }

    // Reconstruct path by walking parent[] back from goal to start.
    std::vector<int> path;
    for (int cur = goal; cur != -1; cur = parent[cur])
    {
        path.push_back(cur);
    }
    std::reverse(path.begin(), path.end());
    return path;
}
