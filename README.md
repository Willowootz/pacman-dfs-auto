# Pac-Man with DFS Autopilot

A little C++17 / [raylib](https://www.raylib.com) Pac-Man clone. The headline
feature is an "Autopilot" mode: hit `A` and the game runs a depth-first
search over the maze, then drives Pac-Man to the next pellet on its own.

I wrote this for a data-structures term project, but it actually plays
pretty well — power pellets, frightened ghosts, score popups, the whole
thing. Released under MIT — see [LICENSE](LICENSE).

---

## Quick start

### Windows (no system installs — bundled portable toolchain)

```powershell
# 1. one-time setup. Downloads ~90 MB into ./tools/ (MinGW + raylib).
powershell -ExecutionPolicy Bypass -File setup.ps1

# 2. build + play
.\build.bat
.\run.bat
```

If you'd rather work in **VS Code**, just open the folder, run the
`setup toolchain` task once, then `Ctrl+Shift+B` to build and `F5` to
debug. Full walkthrough in [README_WINDOWS.md](README_WINDOWS.md).

### Linux (Ubuntu, Codespaces, WSL)

```bash
sudo apt install -y g++ make libraylib-dev
make
./pacman
```

If `libraylib-dev` isn't in your distro's repos, you can build raylib from
source — same five lines you'd find in raylib's own README. `make clean`
wipes the binary and intermediates.

---

## Controls

| Key                | What it does                       |
|--------------------|------------------------------------|
| Arrow keys / `WSD` | Move Pac-Man                       |
| **`A`**            | Toggle DFS Autopilot on / off      |
| `P`                | Pause / resume                     |
| `R`                | Restart (after Win / Lose)         |
| `Space`            | Start the game (Ready screen)      |
| `Esc`              | Quit                               |

Heads up: `A` is the autopilot key, not "left." Use the left arrow if you
want to walk left manually.

---

## How the maze works

`assets/maze.txt` is just a plain text file, one maze row per line. Edit
it, save, rebuild — that's the whole iteration loop, no code changes
needed.

| Glyph     | Meaning                                              |
|-----------|------------------------------------------------------|
| `#`       | Wall                                                 |
| `.`       | Pellet (10 pts)                                      |
| `o`       | Power pellet (50 pts; frightens ghosts for 6 s)      |
| (space)   | Walkable, no pellet                                  |
| `P`       | Pac-Man spawn (exactly one)                          |
| `G`       | Ghost spawn (one or more)                            |

`P` and `G` get converted to walkable empty cells once the maze loads —
they only mark spawn locations.

---

## How the DFS bit works

Every walkable cell becomes a node with id `row * cols + col`. Edges run
between every walkable cell and its (up to four) walkable
neighbours, in a **fixed direction order: Up, Right, Down, Left**. That
fixed order is what makes the autopilot deterministic — the same
start-and-goal pair will always return the same path.

`Pathfinder::dfsPath(maze, start, goal)` is where it all happens. A few
choices worth flagging if you're reading the code:

- **Explicit `std::stack`** rather than recursion. Either was allowed by
  the assignment; I went with the iterative version because it can't blow
  the call stack on a large maze and it keeps the whole algorithm in one
  function.
- **Visited marked at *pop* time**, not push time. This way the
  `parent[]` table records the actual order DFS processed nodes, so when I
  walk it back from the goal I get the path DFS would print if you asked
  it to "trace the chain back to root."
- **Push neighbours in reverse**. Since the stack is LIFO, pushing
  `Left → Down → Right → Up` makes the first pop be `Up`, which gives
  the forward order I actually want.
- **Bail the moment `goal` pops**. Then walk parents back, reverse, done.

When you press `A`, `PacMan::setAutopilot(true, maze)` picks the first
remaining pellet in row-major order as the goal, runs DFS, and stores
the result. Each cell crossing advances `pathIndex` by one. When the
path runs out (or the goal pellet was already eaten because a ghost
chase made me pass through it), the planner runs again for the next
pellet.

There's also a small "stale path" guard — if the next planned cell isn't
adjacent to where Pac-Man is actually standing (which can happen if you
toggle autopilot mid-step), it just re-plans from scratch. No special
case, no edge bug.

The faint green dots and trail line you see while autopilot is on are
the remaining cells in the current plan. I find them oddly satisfying.

---

## Project layout

```
pacman/
├── assets/
│   └── maze.txt              # the maze, edit and rebuild
├── src/
│   ├── main.cpp              # entry point
│   ├── Common.h              # shared constants (cell size, speeds, scoring)
│   ├── Maze.{h,cpp}          # 2-D grid + graph view used by Pathfinder
│   ├── Pathfinder.{h,cpp}    # the actual DFS
│   ├── Entity.{h,cpp}        # shared movement model (Pac-Man + ghosts)
│   ├── PacMan.{h,cpp}        # player input + autopilot integration
│   ├── Ghost.{h,cpp}         # Normal / Frightened / Eaten state machine
│   └── Game.{h,cpp}          # main loop, rendering, scoring, state
├── .vscode/                  # tasks, launch, IntelliSense config
├── tools/                    # MinGW + raylib (gitignored, populated by setup.ps1)
├── Makefile                  # cross-platform build
├── build.bat / run.bat       # Windows convenience scripts
├── setup.ps1                 # downloads the bundled toolchain
├── README.md                 # this file
├── README_WINDOWS.md         # Windows-specific deep-dive
├── LICENSE                   # MIT
└── task_sheet.md             # required for the assignment
```

---

## What I used

- **raylib** (https://www.raylib.com) does graphics, input, and windowing.
  zlib licence. On Windows it's pulled in by `setup.ps1`; on Linux it's
  one apt-install.
- **w64devkit** (https://github.com/skeeto/w64devkit) is the portable
  MinGW-w64 bundle — `g++`, `gdb`, `make`, all of it in a single zip.
  Also pulled in by `setup.ps1` so you don't have to install anything
  system-wide.
- No image or audio assets. Pac-Man, the ghosts, the walls, the pellets —
  all drawn with raylib's primitive calls (`DrawCircleSector`,
  `DrawRectangle`, `DrawTriangle`, etc.). It keeps the repo tiny and
  there's nothing to license.

The maze, the source code, and the design choices are mine. I peeked at
some of the reference Pac-Man repos linked in the assignment for visual
inspiration, but didn't lift any code from them.

---

If something doesn't work, open an issue or ping me. Have fun. 🎮
