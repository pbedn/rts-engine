/*
    Application entry point and high-level loop wiring.
*/
#include <stdio.h>
#include "game/game.h"
#include "game/ui_scale.h"
#include "data/data_runtime.h"
#include "render/render.h"
#include "raylib.h"
#include "palette.h"

static void CenterWindowOnCurrentMonitor(void);

/*
    Entry point.

    main.c is intentionally thin.
    It owns:
    - Window creation
    - High-level game loop
    - Delegation to Game module

    It does NOT:
    - Contain gameplay logic
    - Move units
    - Render directly
*/

int main(void)
{
    char data_error[256] = {0};
    if (!DataRuntime_LoadFromDirectory("data", data_error, (int)sizeof(data_error)))
    {
        fprintf(stderr, "Failed to load gameplay data: %s\n", data_error);
        return 1;
    }

    const int screenWidth = SCREEN_WIDTH;
    const int screenHeight = SCREEN_HEIGHT;

    SetConfigFlags(FLAG_WINDOW_HIGHDPI | FLAG_VSYNC_HINT);

    InitWindow(screenWidth, screenHeight, "RTS Project");
    CenterWindowOnCurrentMonitor();
    SetTextureFilter(GetFontDefault().texture, TEXTURE_FILTER_POINT);
    SetExitKey(KEY_NULL);
    UiScale_Update();
    // printf("Window: %d x %d\n", GetScreenWidth(), GetScreenHeight());
    // printf("Render: %d x %d\n", GetRenderWidth(), GetRenderHeight());
    // printf("Monitor: %d x %d\n", GetMonitorWidth(0), GetMonitorHeight(0));

    // Entire simulation state lives here.
    GameState game;
    Game_Init(&game);
    Render_Init();

    SetTargetFPS(60);

    while (!WindowShouldClose())
    {
        UiScale_Update();
        float dt = GetFrameTime();  // Render-frame delta (seconds)

        Game_ProcessInput(&game);
        Game_UpdateFrame(&game, dt);

        BeginDrawing();
        ClearBackground(BLACK);

        BeginMode2D(UiScale_GetCamera());
        ClearBackground(PALETTE_BACKGROUND);
        Game_Render(&game);
        EndMode2D();

        EndDrawing();
    }

    Render_Shutdown();
    CloseWindow();
    return 0;
}

static void CenterWindowOnCurrentMonitor(void)
{
    int monitor = GetCurrentMonitor();
    int monitor_w = GetMonitorWidth(monitor);
    int monitor_h = GetMonitorHeight(monitor);
    int window_w = GetScreenWidth();
    int window_h = GetScreenHeight();

    int pos_x = (monitor_w - window_w) / 2;
    int pos_y = (monitor_h - window_h) / 2;
    if (pos_x < 0) pos_x = 0;
    if (pos_y < 0) pos_y = 0;

    SetWindowPosition(pos_x, pos_y);
}
