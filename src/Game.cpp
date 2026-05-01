#include "Game.h"

#include "Common.h"

#include "raylib.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <string>

// ---------- Colour palette --------------------------------------------------
//
// Pulled out into named constants so the maze + HUD share a coherent look.
namespace
{
constexpr Color COL_BG          = {  0,   0,   0, 255};
constexpr Color COL_WALL_FILL   = { 18,  20,  90, 255};
constexpr Color COL_WALL_EDGE   = { 80, 130, 240, 255};
constexpr Color COL_PELLET      = {255, 220, 180, 255};
constexpr Color COL_POWER       = {255, 230, 200, 255};
constexpr Color COL_PACMAN      = {255, 220,   0, 255};
constexpr Color COL_PACMAN_RIM  = {220, 170,   0, 255};
// Classic-arcade-style per-ghost palette: Blinky / Pinky / Inky / Clyde.
// Anything beyond index 3 wraps around.
constexpr Color GHOST_PALETTE[4] = {
    {230,  40,  60, 255},  // Blinky (red)
    {255, 184, 222, 255},  // Pinky  (pink)
    {120, 220, 240, 255},  // Inky   (cyan)
    {255, 165,  30, 255},  // Clyde  (orange)
};
constexpr Color COL_GHOST_FRIGHT    = { 50,  60, 220, 255};
constexpr Color COL_GHOST_FLASH     = {245, 245, 255, 255};
constexpr Color COL_AUTO_DOT    = {120, 230, 140, 200};
constexpr Color COL_AUTO_LINE   = { 80, 180, 110, 100};
constexpr Color COL_HUD_DIVIDER = { 30,  40, 120, 255};
constexpr Color COL_SCORE       = {255, 220,   0, 255};
constexpr Color COL_PELLET_HUD  = {235, 235, 235, 255};
constexpr Color COL_OVERLAY_DIM = {  0,   0,   0, 200};
constexpr Color COL_OVERLAY_PAUSE = {  0,   0,   0, 180};
constexpr Color COL_POPUP       = {255, 245, 180, 255};
}  // namespace

// ---------------------------------------------------------------------------

Game::Game(const std::string& mazePath_)
    : mazePath(mazePath_),
      maze(mazePath_),
      pacman(0, 0)  // placeholder, replaced by initializeEntities()
{
    initializeEntities();
}

void Game::initializeEntities()
{
    int pr, pc;
    maze.getPacManSpawn(pr, pc);
    pacman = PacMan(pr, pc);

    ghosts.clear();
    for (int i = 0; i < maze.getGhostSpawnCount(); i++)
    {
        int gr, gc;
        maze.getGhostSpawn(i, gr, gc);
        ghosts.emplace_back(gr, gc, 0xCAFE0001u + static_cast<unsigned>(i));
    }

    popups.clear();
    state           = State::Ready;
    frightenedTimer = 0.0f;
}

void Game::resetGame()
{
    maze = Maze(mazePath);
    initializeEntities();
}

void Game::run()
{
    using namespace common;

    const int width  = maze.getCols() * CELL_SIZE;
    const int height = HUD_HEIGHT + maze.getRows() * CELL_SIZE;

    // Use 4x MSAA for smoother circle/triangle edges (Pac-Man, ghosts).
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(width, height, "Pac-Man (DFS Autopilot)");
    SetTargetFPS(60);

    int unreachable = 0;
    if (!maze.verifyConnectivity(unreachable))
    {
        TraceLog(LOG_WARNING,
                 "Maze has %d walkable cell(s) unreachable from Pac-Man's spawn.",
                 unreachable);
    }

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();
        if (dt > 0.05f)
        {
            dt = 0.05f;
        }

        handleInput();
        if (state == State::Playing)
        {
            update(dt);
        }
        draw();
    }

    CloseWindow();
}

void Game::handleInput()
{
    if (state == State::Ready && IsKeyPressed(KEY_SPACE))
    {
        state = State::Playing;
    }

    if ((state == State::Won || state == State::Lost) && IsKeyPressed(KEY_R))
    {
        resetGame();
        state = State::Playing;
    }

    if (state == State::Playing && IsKeyPressed(KEY_P))
    {
        state = State::Paused;
    }
    else if (state == State::Paused && IsKeyPressed(KEY_P))
    {
        state = State::Playing;
    }

    if (state != State::Playing)
    {
        return;
    }

    if (IsKeyPressed(KEY_A))
    {
        pacman.setAutopilot(!pacman.isAutopilot(), maze);
    }

    if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W))
    {
        pacman.setDesiredDirection(-1, 0);
    }
    else if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S))
    {
        pacman.setDesiredDirection(1, 0);
    }
    else if (IsKeyDown(KEY_LEFT))
    {
        pacman.setDesiredDirection(0, -1);
    }
    else if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D))
    {
        pacman.setDesiredDirection(0, 1);
    }
}

void Game::update(float dt)
{
    pacman.update(dt, maze);

    // Power-pellet trigger.
    if (pacman.consumePowerEatenFlag())
    {
        frightenedTimer = common::FRIGHTENED_DURATION;
        for (auto& g : ghosts)
        {
            g.setFrightened();
        }
    }

    // Frightened countdown.
    if (frightenedTimer > 0.0f)
    {
        frightenedTimer -= dt;
        if (frightenedTimer <= 0.0f)
        {
            frightenedTimer = 0.0f;
            for (auto& g : ghosts)
            {
                g.endFrightenedState();
            }
        }
    }

    for (auto& g : ghosts)
    {
        g.update(dt, maze);
        g.tickStateTimers(dt);
    }

    // Collision (continuous, pixel-distance based).
    const float pacX = pacman.getDrawX(common::CELL_SIZE);
    const float pacY = pacman.getDrawY(common::CELL_SIZE) + common::HUD_HEIGHT;
    for (auto& g : ghosts)
    {
        if (g.getState() == Ghost::State::Eaten)
        {
            continue;
        }
        float gx   = g.getDrawX(common::CELL_SIZE);
        float gy   = g.getDrawY(common::CELL_SIZE) + common::HUD_HEIGHT;
        float dx   = gx - pacX;
        float dy   = gy - pacY;
        float dist = std::sqrt(dx * dx + dy * dy);
        if (dist < common::CELL_SIZE * 0.55f)
        {
            if (g.getState() == Ghost::State::Frightened)
            {
                g.becomeEaten();
                pacman.addScore(common::SCORE_GHOST);
                popups.push_back({gx, gy, common::SCORE_GHOST, 0.0f});
            }
            else
            {
                state = State::Lost;
            }
        }
    }

    // Age + retire popups (lifetime ~0.8 s).
    for (auto& p : popups)
    {
        p.age += dt / 0.8f;
    }
    popups.erase(std::remove_if(popups.begin(), popups.end(),
                                [](const ScorePopup& p) { return p.age >= 1.0f; }),
                 popups.end());

    if (maze.pelletsRemaining() == 0)
    {
        state = State::Won;
    }
}

void Game::draw()
{
    BeginDrawing();
    ClearBackground(COL_BG);

    drawMaze();
    if (pacman.isAutopilot())
    {
        drawAutopilotPath();
    }
    drawPacMan();
    for (size_t i = 0; i < ghosts.size(); i++)
    {
        drawGhost(ghosts[i], static_cast<int>(i));
    }

    // Score popups float above everything else (but below the HUD).
    for (const auto& p : popups)
    {
        float yOff = -p.age * 28.0f;
        unsigned char a = static_cast<unsigned char>((1.0f - p.age) * 255);
        Color c = COL_POPUP;
        c.a = a;
        std::string s = "+" + std::to_string(p.value);
        int w = MeasureText(s.c_str(), 20);
        DrawText(s.c_str(),
                 static_cast<int>(p.x) - w / 2,
                 static_cast<int>(p.y + yOff),
                 20, c);
    }

    drawHUD();
    drawOverlay();

    EndDrawing();
}

void Game::drawMaze()
{
    using namespace common;
    const int rows = maze.getRows();
    const int cols = maze.getCols();

    // Pass 1: solid fills for every wall cell.
    for (int r = 0; r < rows; r++)
    {
        for (int c = 0; c < cols; c++)
        {
            if (maze.at(r, c) == '#')
            {
                int x = c * CELL_SIZE;
                int y = HUD_HEIGHT + r * CELL_SIZE;
                DrawRectangle(x, y, CELL_SIZE, CELL_SIZE, COL_WALL_FILL);
            }
        }
    }

    // Pass 2: only draw wall borders on edges that face open space.  This
    // gives a continuous outline around each wall blob -- adjacent wall
    // cells share their border seamlessly instead of getting a grid pattern.
    constexpr int T = 2;  // border thickness in pixels
    for (int r = 0; r < rows; r++)
    {
        for (int c = 0; c < cols; c++)
        {
            if (maze.at(r, c) != '#')
            {
                continue;
            }
            int x = c * CELL_SIZE;
            int y = HUD_HEIGHT + r * CELL_SIZE;
            if (!maze.isWall(r - 1, c))
            {
                DrawRectangle(x, y, CELL_SIZE, T, COL_WALL_EDGE);
            }
            if (!maze.isWall(r + 1, c))
            {
                DrawRectangle(x, y + CELL_SIZE - T, CELL_SIZE, T, COL_WALL_EDGE);
            }
            if (!maze.isWall(r, c - 1))
            {
                DrawRectangle(x, y, T, CELL_SIZE, COL_WALL_EDGE);
            }
            if (!maze.isWall(r, c + 1))
            {
                DrawRectangle(x + CELL_SIZE - T, y, T, CELL_SIZE, COL_WALL_EDGE);
            }
        }
    }

    // Pass 3: pellets and power pellets.
    for (int r = 0; r < rows; r++)
    {
        for (int c = 0; c < cols; c++)
        {
            char ch = maze.at(r, c);
            int  cx = c * CELL_SIZE + CELL_SIZE / 2;
            int  cy = HUD_HEIGHT + r * CELL_SIZE + CELL_SIZE / 2;

            if (ch == '.')
            {
                DrawCircle(cx, cy, 2.5f, COL_PELLET);
            }
            else if (ch == 'o')
            {
                // Power pellet: outer glow + inner circle, both pulsing.
                float t       = static_cast<float>(GetTime() * 5.5);
                float pulse   = 0.5f + 0.5f * std::sin(t);
                float glowR   = CELL_SIZE * (0.42f + 0.08f * pulse);
                float coreR   = CELL_SIZE * (0.22f + 0.06f * pulse);
                Color glow    = COL_POWER;
                glow.a        = static_cast<unsigned char>(60 + 60 * pulse);
                DrawCircle(cx, cy, glowR, glow);
                DrawCircle(cx, cy, coreR, COL_POWER);
            }
        }
    }
}

void Game::drawAutopilotPath()
{
    using namespace common;
    const auto& path = pacman.getPlannedPath();
    const int   idx  = pacman.getPlannedPathIndex();
    if (idx >= static_cast<int>(path.size()))
    {
        return;
    }

    // Connecting line first (under the dots).
    for (int i = idx; i + 1 < static_cast<int>(path.size()); i++)
    {
        int r1, c1, r2, c2;
        maze.nodeToCell(path[i],     r1, c1);
        maze.nodeToCell(path[i + 1], r2, c2);
        Vector2 a{ static_cast<float>(c1 * CELL_SIZE + CELL_SIZE / 2),
                   static_cast<float>(HUD_HEIGHT + r1 * CELL_SIZE + CELL_SIZE / 2) };
        Vector2 b{ static_cast<float>(c2 * CELL_SIZE + CELL_SIZE / 2),
                   static_cast<float>(HUD_HEIGHT + r2 * CELL_SIZE + CELL_SIZE / 2) };
        DrawLineEx(a, b, 2.0f, COL_AUTO_LINE);
    }

    // Dots on each upcoming planned cell.
    for (int i = idx; i < static_cast<int>(path.size()); i++)
    {
        int r, c;
        maze.nodeToCell(path[i], r, c);
        int cx = c * CELL_SIZE + CELL_SIZE / 2;
        int cy = HUD_HEIGHT + r * CELL_SIZE + CELL_SIZE / 2;
        DrawCircle(cx, cy, 3.5f, COL_AUTO_DOT);
    }
}

void Game::drawPacMan()
{
    using namespace common;
    const float x      = pacman.getDrawX(CELL_SIZE);
    const float y      = pacman.getDrawY(CELL_SIZE) + HUD_HEIGHT;
    const float radius = CELL_SIZE * 0.46f;

    float angleDeg;
    int dr = pacman.getDirRow();
    int dc = pacman.getDirCol();
    if (dc > 0)        angleDeg = 0;
    else if (dr > 0)   angleDeg = 90;
    else if (dc < 0)   angleDeg = 180;
    else if (dr < 0)   angleDeg = 270;
    else               angleDeg = 0;

    // sin^2 mouth animation: smoothly opens then closes, starts at 0.
    float mouthHalfDeg = 0.0f;
    if (pacman.moving())
    {
        float s = std::sin(static_cast<float>(GetTime()) * 6.5f);
        mouthHalfDeg = 32.0f * s * s;
    }

    if (mouthHalfDeg < 0.5f)
    {
        DrawCircleV(Vector2{x, y}, radius, COL_PACMAN);
    }
    else
    {
        DrawCircleSector(Vector2{x, y}, radius,
                         angleDeg + mouthHalfDeg,
                         angleDeg + 360.0f - mouthHalfDeg,
                         48, COL_PACMAN);
    }
    // Subtle rim ring for definition.
    DrawCircleLines(static_cast<int>(x), static_cast<int>(y),
                    radius, COL_PACMAN_RIM);
}

void Game::drawGhost(const Ghost& g, int idx)
{
    using namespace common;
    const float x = g.getDrawX(CELL_SIZE);
    const float y = g.getDrawY(CELL_SIZE) + HUD_HEIGHT;
    const float r = CELL_SIZE * 0.45f;

    const Color baseColor = GHOST_PALETTE[idx % 4];
    Color bodyColor       = baseColor;
    Color pupilColor      = BLACK;
    bool  drawBody        = true;
    bool  frightenedFlash = false;

    switch (g.getState())
    {
    case Ghost::State::Normal:
        bodyColor = baseColor;
        break;
    case Ghost::State::Frightened:
        if (frightenedTimer > 0.0f && frightenedTimer < 1.5f &&
            static_cast<int>(GetTime() * 6.0) % 2 == 0)
        {
            bodyColor       = COL_GHOST_FLASH;
            pupilColor      = baseColor;
            frightenedFlash = true;
        }
        else
        {
            bodyColor = COL_GHOST_FRIGHT;
        }
        break;
    case Ghost::State::Eaten:
        drawBody = false;
        break;
    }

    if (drawBody)
    {
        // Top half-circle (the dome).
        DrawCircleV(Vector2{x, y - r * 0.20f}, r, bodyColor);
        // Body rectangle below the dome.
        DrawRectangle(static_cast<int>(x - r),
                      static_cast<int>(y - r * 0.20f),
                      static_cast<int>(2 * r),
                      static_cast<int>(r * 1.05f),
                      bodyColor);

        // Wavy bottom: 4 downward triangles cut out of the body in the
        // background colour.  The middle pair sits a touch deeper than
        // the outer pair for a more organic profile.
        constexpr int WAVES = 4;
        const float baseY = y + r * 0.85f;
        const float topY  = y + r * 0.62f;
        const float w     = (2 * r) / static_cast<float>(WAVES);
        for (int i = 0; i < WAVES; i++)
        {
            float xL = x - r + i * w;
            float xR = xL + w;
            float xM = (xL + xR) * 0.5f;
            // Slightly deeper notch in the centre two waves.
            float depthY = baseY + ((i == 1 || i == 2) ? r * 0.08f : 0.0f);
            DrawTriangle(Vector2{xL, topY},
                         Vector2{xM, depthY},
                         Vector2{xR, topY},
                         COL_BG);
        }
    }

    // Eyes.
    if (g.getState() == Ghost::State::Frightened && !frightenedFlash)
    {
        // Frightened: small white eyes and a wavy mouth instead of pupils.
        const float eyeR       = r * 0.18f;
        const float eyeOffsetX = r * 0.32f;
        const float eyeOffsetY = -r * 0.20f;
        DrawCircleV(Vector2{x - eyeOffsetX, y + eyeOffsetY}, eyeR, RAYWHITE);
        DrawCircleV(Vector2{x + eyeOffsetX, y + eyeOffsetY}, eyeR, RAYWHITE);

        // Wavy mouth: 3 small triangles forming a zigzag.
        const float mouthY = y + r * 0.10f;
        const float mw     = r * 0.30f;
        for (int i = 0; i < 3; i++)
        {
            float xL = x - r * 0.45f + i * mw;
            float xR = xL + mw;
            float dip = (i % 2 == 0) ? r * 0.08f : -r * 0.08f;
            DrawLineEx(Vector2{xL, mouthY - dip},
                       Vector2{xR, mouthY + dip},
                       2.0f, RAYWHITE);
        }
    }
    else
    {
        const float eyeR       = r * 0.27f;
        const float eyeOffsetX = r * 0.38f;
        const float eyeOffsetY = -r * 0.20f;
        DrawCircleV(Vector2{x - eyeOffsetX, y + eyeOffsetY}, eyeR, RAYWHITE);
        DrawCircleV(Vector2{x + eyeOffsetX, y + eyeOffsetY}, eyeR, RAYWHITE);

        // Pupils that look in the direction of motion.
        const float pupilOffset = eyeR * 0.45f;
        const int   gdr         = g.getDirRow();
        const int   gdc         = g.getDirCol();
        const float pupX        = gdc * pupilOffset;
        const float pupY        = gdr * pupilOffset;
        DrawCircleV(Vector2{x - eyeOffsetX + pupX, y + eyeOffsetY + pupY},
                    eyeR * 0.55f, pupilColor);
        DrawCircleV(Vector2{x + eyeOffsetX + pupX, y + eyeOffsetY + pupY},
                    eyeR * 0.55f, pupilColor);
    }
}

void Game::drawHUD()
{
    using namespace common;
    const int width = GetScreenWidth();

    std::string scoreStr = "SCORE  " + std::to_string(pacman.getScore());
    DrawText(scoreStr.c_str(), 14, 16, 22, COL_SCORE);

    std::string pelletsStr = std::to_string(maze.pelletsRemaining()) + " pellets";
    int pelletsW = MeasureText(pelletsStr.c_str(), 18);
    DrawText(pelletsStr.c_str(), (width - pelletsW) / 2, 18, 18, COL_PELLET_HUD);

    if (pacman.isAutopilot())
    {
        const char* msg = "AUTOPILOT  ON  (DFS)";
        int w = MeasureText(msg, 18);
        DrawText(msg, width - w - 14, 18, 18, GREEN);
    }
    else
    {
        const char* msg = "[A] AUTOPILOT";
        int w = MeasureText(msg, 18);
        DrawText(msg, width - w - 14, 18, 18, DARKGRAY);
    }

    // Thin divider between HUD and play area.
    DrawRectangle(0, HUD_HEIGHT - 2, width, 2, COL_HUD_DIVIDER);
}

void Game::drawOverlay()
{
    const int width  = GetScreenWidth();
    const int height = GetScreenHeight();

    auto drawCentered = [&](const char* s, int y, int size, Color color)
    {
        int w = MeasureText(s, size);
        DrawText(s, (width - w) / 2, y, size, color);
    };

    if (state == State::Ready)
    {
        DrawRectangle(0, 0, width, height, COL_OVERLAY_DIM);

        // Pulsing title.
        float pulse = 0.5f + 0.5f * std::sin(static_cast<float>(GetTime()) * 3.0f);
        int titleSize = static_cast<int>(56.0f + pulse * 6.0f);
        unsigned char a = static_cast<unsigned char>(220 + 35 * pulse);
        Color titleColor = COL_PACMAN;
        titleColor.a = a;
        drawCentered("PAC-MAN", height / 2 - 110, titleSize, titleColor);
        drawCentered("DFS Autopilot edition", height / 2 - 50, 16, GRAY);

        drawCentered("Press SPACE to start", height / 2 + 0,  24, RAYWHITE);
        drawCentered("Arrows or WSD: move",        height / 2 + 50, 16, GRAY);
        drawCentered("A: toggle DFS autopilot",    height / 2 + 72, 16, GRAY);
        drawCentered("P: pause   R: restart",      height / 2 + 94, 16, GRAY);
    }
    else if (state == State::Paused)
    {
        DrawRectangle(0, 0, width, height, COL_OVERLAY_PAUSE);
        drawCentered("PAUSED",            height / 2 - 30, 48, RAYWHITE);
        drawCentered("Press P to resume", height / 2 + 30, 22, GRAY);
    }
    else if (state == State::Won)
    {
        DrawRectangle(0, 0, width, height, COL_OVERLAY_PAUSE);
        drawCentered("YOU WIN!", height / 2 - 30, 56, GREEN);
        std::string s = "Final score: " + std::to_string(pacman.getScore());
        drawCentered(s.c_str(), height / 2 + 30, 22, RAYWHITE);
        drawCentered("Press R to restart", height / 2 + 70, 18, GRAY);
    }
    else if (state == State::Lost)
    {
        DrawRectangle(0, 0, width, height, COL_OVERLAY_PAUSE);
        drawCentered("GAME OVER",         height / 2 - 30, 56, RED);
        std::string s = "Final score: " + std::to_string(pacman.getScore());
        drawCentered(s.c_str(), height / 2 + 30, 22, RAYWHITE);
        drawCentered("Press R to restart", height / 2 + 70, 18, GRAY);
    }
}
