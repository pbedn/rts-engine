/*
    Render dispatcher.

    This file keeps only top-level scene routing and path debug overlay.
    Scene-specific drawing lives in smaller render_* translation units.
*/

#include "raylib.h"
#include "render.h"
#include "render_internal.h"
#include "../game/constants.h"
#include "../core/coords.h"

void Render_Draw(GameState *game)
{
    switch (game->active_scene)
    {
        case SCENE_MENU:
            Render_DrawMenuScene(game);
            return;
        case SCENE_EDITOR:
            Render_DrawEditorScene(game);
            return;
        case SCENE_TECH:
            Render_DrawTechScene(game);
            return;
        case SCENE_OPTIONS:
            Render_DrawOptionsScene(game);
            return;
        case SCENE_GAME_OVER:
            Render_DrawGameOverScene(game);
            return;
        case SCENE_MATCH:
        default:
            Render_DrawMatchScene(game);
            return;
    }
}

void Render_DrawPathDebug(const GameState *game)
{
    if (!game->debug_draw_pathfinding || game->debug_last_path.length <= 0)
    {
        return;
    }

    const Path *path = &game->debug_last_path;
    for (int ty = 0; ty < MAP_HEIGHT; ++ty)
    {
        for (int tx = 0; tx < MAP_WIDTH; ++tx)
        {
            int index = ty * MAP_WIDTH + tx;
            Vector2 pos = Map_TileToWorld(tx, ty);

            if (path->debug_closed[index])
            {
                DrawRectangle((int)pos.x, (int)pos.y, TILE_SIZE, TILE_SIZE, (Color){255, 0, 0, 80});
            }
            if (path->debug_open[index])
            {
                DrawRectangle((int)pos.x, (int)pos.y, TILE_SIZE, TILE_SIZE, (Color){0, 0, 255, 80});
            }
            if (path->debug_in_path[index])
            {
                DrawRectangle((int)pos.x, (int)pos.y, TILE_SIZE, TILE_SIZE, (Color){0, 255, 0, 120});
            }
        }
    }
}
