# Quick start — Windows + VS Code

This folder contains everything you need to build and play the Pac-Man
project on Windows, with a portable C++ toolchain (no system installs).

## First-time setup (once per machine, ~2 min)

Download the bundled C++ toolchain (w64devkit) and raylib SDK into
`tools\`.  Pick whichever you prefer — they all do the same thing:

* **VS Code:** open this folder (`File → Open Folder`), then run the
  **"setup toolchain"** task (`Ctrl+Shift+P` → `Tasks: Run Task` →
  `setup toolchain`).
* **PowerShell:** right-click `setup.ps1` → **Run with PowerShell**.
* **Command line:** `powershell -ExecutionPolicy Bypass -File setup.ps1`.

The script grabs ~90 MB and extracts it to `tools\w64devkit\` and
`tools\raylib\`.  It's safe to re-run — it skips downloads that already
exist.

## Build & run

After setup, you have three ways to play:

| What                                                      | How                                       |
|-----------------------------------------------------------|-------------------------------------------|
| Build only                                                | `build.bat`  *(or `Ctrl+Shift+B` in VS Code)* |
| Build + launch the game                                   | `run.bat`                                 |
| Build + launch under the gdb debugger (breakpoints, etc.) | Press **F5** in VS Code                   |
| Clean (delete `pacman.exe` and intermediate `.o` files)   | `build.bat clean`                         |

The build produces `pacman.exe` next to this README.  It's a single
self-contained executable — `raylib` is statically linked, so there's
no DLL to ship alongside it.

## Controls

| Key              | Action                          |
|------------------|---------------------------------|
| Arrow keys / WSD | Move Pac-Man                    |
| **A**            | Toggle DFS Autopilot on / off   |
| P                | Pause / resume                  |
| R                | Restart (after Win / Lose)      |
| Space            | Start the game (Ready screen)   |
| Esc              | Quit                            |

## Where things live

```
pacman\
├── src\                        # all C++ source
├── assets\maze.txt             # editable maze layout
├── tools\
│   ├── w64devkit\              # portable MinGW-w64 (downloaded by setup.ps1)
│   └── raylib\                 # raylib SDK (downloaded by setup.ps1)
├── .vscode\                    # VS Code build / debug / IntelliSense config
├── Makefile                    # cross-platform build (Windows + Linux)
├── build.bat / run.bat         # Windows convenience scripts
├── setup.ps1                   # one-time toolchain downloader
├── README.md                   # general project docs
├── README_WINDOWS.md           # this file
└── task_sheet.md               # required deliverable for the assignment
```

## Troubleshooting

* **"setup.ps1 cannot be loaded because running scripts is disabled."**
  Run from VS Code's task instead, or invoke it as
  `powershell -ExecutionPolicy Bypass -File setup.ps1` — the bundled
  scripts already do this.
* **"raylib.h: No such file or directory"** on build — `setup.ps1`
  hasn't been run yet (or didn't finish).
* **VS Code shows red squiggles on `#include "raylib.h"`** — open
  `.vscode\c_cpp_properties.json`, hit "Reset" on IntelliSense, or just
  reload the window (`Ctrl+Shift+P` → `Developer: Reload Window`).
* **Game launches but the window is tiny / huge** — adjust `CELL_SIZE`
  in `src\Common.h` and rebuild.
