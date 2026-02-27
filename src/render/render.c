/*
    Render dispatcher.

    This file keeps only top-level scene routing and path debug overlay.
    Scene-specific drawing lives in smaller render_* translation units.
*/

#include "render.h"

#include "raylib.h"
#include "render_assets.h"
#include "render_internal.h"
#include "../game/constants.h"
#include "../game/ui_scale.h"
#include "../game/world_camera.h"
#include "../core/coords.h"

void Render_Init(void)
{
    RenderAssets_Init();
}

void Render_Shutdown(void)
{
    RenderAssets_Shutdown();
}

void Render_Draw(GameState *game)
{
    switch (game->active_scene)
    {
        case SCENE_MENU:
            Render_DrawMenuScene(game);
            break;
        case SCENE_EDITOR:
            Render_DrawEditorScene(game);
            break;
        case SCENE_TECH:
            Render_DrawTechScene(game);
            break;
        case SCENE_OPTIONS:
            Render_DrawOptionsScene(game);
            break;
        case SCENE_GAME_OVER:
            Render_DrawGameOverScene(game);
            break;
        case SCENE_MATCH:
        default:
            Render_DrawMatchScene(game);
            break;
    }

    if (game->active_scene == SCENE_MENU)
    {
        int version_y = UiScale_GetVirtualHeight() - 18;
        DrawText(GAME_VERSION_TEXT, 8, version_y, 14, (Color){170, 182, 198, 210});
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
            pos = WorldCamera_WorldToVirtual(&game->world_camera, pos);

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
