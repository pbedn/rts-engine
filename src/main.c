#include <stdio.h>
#include "game/game.h"
#include "raylib.h"
#include "palette.h"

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
    const int screenWidth = SCREEN_WIDTH;
    const int screenHeight = SCREEN_HEIGHT;

    SetConfigFlags(FLAG_WINDOW_HIGHDPI | FLAG_VSYNC_HINT | FLAG_WINDOW_RESIZABLE);

    InitWindow(screenWidth, screenHeight, "RTS Project");
    SetWindowMinSize(screenWidth, screenHeight);
    // printf("Window: %d x %d\n", GetScreenWidth(), GetScreenHeight());
    // printf("Render: %d x %d\n", GetRenderWidth(), GetRenderHeight());
    // printf("Monitor: %d x %d\n", GetMonitorWidth(0), GetMonitorHeight(0));

    // Entire simulation state lives here.
    GameState game;
    Game_Init(&game);

    SetTargetFPS(60);

    while (!WindowShouldClose())
    {
        float dt = GetFrameTime();  // Time since last frame (seconds)

        Game_ProcessInput(&game);
        Game_Update(&game, dt);

        BeginDrawing();
        ClearBackground(PALETTE_BACKGROUND);
        
        Game_Render(&game);
        
        EndDrawing();
    }

    CloseWindow();
    return 0;
}
