#include "Game.h"

#include <cstdio>
#include <stdexcept>
#include <string>

// Entry point.  Loads the maze (path overridable via argv[1]) and runs
// the raylib game loop.  All real logic lives in Game::run().
int main(int argc, char* argv[])
{
    std::string mazePath = "assets/maze.txt";
    if (argc > 1)
    {
        mazePath = argv[1];
    }

    try
    {
        Game game(mazePath);
        game.run();
    }
    catch (const std::exception& ex)
    {
        std::fprintf(stderr, "Fatal: %s\n", ex.what());
        return 1;
    }
    return 0;
}
