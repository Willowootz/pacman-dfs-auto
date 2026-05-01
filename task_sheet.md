# Task Sheet — Pac-Man with DFS Autopilot

**Team size:** 1 (solo).
**Member:** _[your name here]_

The assignment requires a task sheet even for solo squads.  All tasks
below are owned by the single team member.

## Tasks → code

| # | Task                                                                                       | Files / functions                                                                                              |
|---|--------------------------------------------------------------------------------------------|----------------------------------------------------------------------------------------------------------------|
| 1 | Maze format design (glyph alphabet, P/G markers, power pellets) and the actual maze layout | `assets/maze.txt`                                                                                              |
| 2 | Maze loading, validation, pellet bookkeeping, spawn extraction                             | `Maze::Maze`, `Maze::eatPellet`, `Maze::pelletsRemaining`, `Maze::getPacManSpawn`, `Maze::getGhostSpawn`       |
| 3 | Maze-as-graph view and connectivity self-check                                             | `Maze::cellToNode`, `Maze::nodeToCell`, `Maze::neighborsInOrder`, `Maze::verifyConnectivity`                   |
| 4 | DFS pathfinder (explicit stack, deterministic neighbour order, visited at pop)             | `Pathfinder::dfsPath`                                                                                          |
| 5 | Shared movement model (cell-snap + sub-cell interpolation, multi-cell `dt` safety)         | `Entity::update`, `Entity::canMove`, `Entity::getDrawX`/`getDrawY`                                             |
| 6 | Pac-Man manual control: input buffering, mid-step reverse, wall stop                       | `PacMan::setDesiredDirection`, `PacMan::decideNewDirection`                                                    |
| 7 | Pac-Man autopilot: goal selection, plan execution, stale-path replan                       | `PacMan::setAutopilot`, `PacMan::recomputePath`, autopilot branch of `PacMan::decideNewDirection`              |
| 8 | Ghost AI: random + no-reverse Normal, slower-reverse Frightened, Manhattan-greedy Eaten    | `Ghost::decideNewDirection`, `Ghost::setFrightened`, `Ghost::becomeEaten`, `Ghost::endFrightenedState`         |
| 9 | Game state machine, scoring, frightened timer, collision detection, win / lose / restart  | `Game::update`, `Game::handleInput`, `Game::resetGame`                                                         |
|10 | Rendering: walls, pellets, animated Pac-Man mouth, ghost sprites, autopilot path overlay   | `Game::drawMaze`, `Game::drawPacMan`, `Game::drawGhost`, `Game::drawAutopilotPath`, `Game::drawHUD`, `Game::drawOverlay` |
|11 | HUD overlays: Ready / Paused / Won / Lost screens with control hints                       | `Game::drawOverlay`                                                                                            |
|12 | Build system + documentation (README, this task sheet)                                     | `Makefile`, `README.md`, `task_sheet.md`                                                                       |

## Estimated effort

Roughly even across the four buckets — graph + DFS, movement model,
game / rendering loop, and polish + docs — at about 25 % each.  Solo
project, so no split percentages required by the rubric.

## Items the author can defend in the oral

* Why explicit-stack DFS rather than recursion (call-stack safety,
  single-function self-containment).
* Why visited-at-pop rather than visited-at-push (parent tree matches the
  actual processing order; cleaner path reconstruction).
* Why neighbours are pushed in reverse order (LIFO stack inverts the
  fixed Up / Right / Down / Left preference back to forward).
* How "nearest pellet by index order" is implemented as
  `Maze::firstPelletNode` (row-major scan), giving deterministic ties.
* How the autopilot recovers when toggled mid-step (stale-path guard
  re-plans from the cell Pac-Man is actually standing on).
* Why Hoare-style mid-step reverse exists for both Pac-Man (player
  responsiveness) and frightened ghosts (classic arcade behaviour).
