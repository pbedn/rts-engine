#include "../core/gamestate.h"
#include "../input/input.h"
#include "../render/render.h"
#include "../core/command.h"
#include "../core/building.h"

static void Game_ApplySelection(GameState *game);
static bool Game_PointInsideRect(int x, int y, int rx, int ry, int rw, int rh);
static void Game_HandleBuildRequest(GameState *game);

/*
    Game module orchestrates subsystems.

    It owns:
    - Map
    - Units
    - Global time

    It delegates:
    - Input handling
    - Rendering
*/

void Game_Init(GameState *game)
{
    static const int initial_positions[][2] = {
        {5, 5},
        {7, 5},
        {5, 7},
        {7, 7}
    };

    Map_Init(&game->map);

    game->unit_count = (int)(sizeof(initial_positions) / sizeof(initial_positions[0]));
    for (int i = 0; i < game->unit_count; ++i)
    {
        Unit_Init(&game->units[i], &game->map, initial_positions[i][0], initial_positions[i][1]);
        game->units[i].id = i;
    }

    game->time = 0.0f;

    game->building_count = 0;
    game->debug_draw_pathfinding = false;
    game->debug_last_path = (Path){0};
    game->build_mode_enabled = false;
    game->selection_box = (SelectionBox){0};
    game->input = (PendingInput){0};
}

void Game_ProcessInput(GameState *game)
{
    // Input modifies simulation state via commands
    Input_Process(game);
}

void Game_Update(GameState *game, float dt)
{
    // Advance global time
    game->time += dt;

    if (game->input.has_selection_request)
    {
        Game_ApplySelection(game);
        game->input.has_selection_request = false;
    }

    if (game->input.has_build_request)
    {
        Game_HandleBuildRequest(game);
        game->input.has_build_request = false;
    }

    if (game->input.has_move_order)
    {
        if (GameState_CanIssueMove(game, game->input.move_tx, game->input.move_ty))
        {
            for (int i = 0; i < game->unit_count; ++i)
            {
                Unit *unit = &game->units[i];
                if (!unit->selected)
                    continue;

                Command_MoveUnit(
                    unit,
                    &game->map,
                    game->input.move_tx,
                    game->input.move_ty,
                    &game->debug_last_path
                );
            }
        }
        game->input.has_move_order = false;
    }

    // Update simulation objects
    for (int i = 0; i < game->unit_count; ++i)
    {
        Unit_Update(&game->units[i], &game->map, dt);
    }
}

void Game_Render(GameState *game)
{
    // Rendering is delegated to render module
    Render_Draw(game);

    Render_DrawPathDebug(game);
}

static void Game_ApplySelection(GameState *game)
{
    int x0 = game->input.selection_start_x;
    int y0 = game->input.selection_start_y;
    int x1 = game->input.selection_end_x;
    int y1 = game->input.selection_end_y;
    int rx = x0 < x1 ? x0 : x1;
    int ry = y0 < y1 ? y0 : y1;
    int rw = x0 < x1 ? (x1 - x0) : (x0 - x1);
    int rh = y0 < y1 ? (y1 - y0) : (y0 - y1);

    // Tiny drag is treated as a single-click selection.
    if (rw <= 4 && rh <= 4)
    {
        int click_tx = x1 / TILE_SIZE;
        int click_ty = y1 / TILE_SIZE;
        bool any_selected = false;

        for (int i = 0; i < game->unit_count; ++i)
        {
            Unit *unit = &game->units[i];
            unit->selected = (unit->tx == click_tx && unit->ty == click_ty);
            any_selected = any_selected || unit->selected;
        }

        if (!any_selected)
        {
            for (int i = 0; i < game->unit_count; ++i)
            {
                game->units[i].selected = false;
            }
        }
        return;
    }

    for (int i = 0; i < game->unit_count; ++i)
    {
        Unit *unit = &game->units[i];
        int center_x = (int)(unit->wx + TILE_SIZE / 2);
        int center_y = (int)(unit->wy + TILE_SIZE / 2);
        unit->selected = Game_PointInsideRect(center_x, center_y, rx, ry, rw, rh);
    }
}

static bool Game_PointInsideRect(int x, int y, int rx, int ry, int rw, int rh)
{
    return x >= rx && x <= (rx + rw) &&
           y >= ry && y <= (ry + rh);
}

static void Game_HandleBuildRequest(GameState *game)
{
    int tx = game->input.build_tx;
    int ty = game->input.build_ty;

    if (game->building_count >= MAX_BUILDINGS)
    {
        return;
    }

    if (!GameState_CanPlaceBuilding(game, tx, ty, BUILDING_FOOTPRINT_W, BUILDING_FOOTPRINT_H))
    {
        return;
    }

    Building *building = &game->buildings[game->building_count];
    Building_Init(
        building,
        game->building_count,
        tx,
        ty,
        BUILDING_FOOTPRINT_W,
        BUILDING_FOOTPRINT_H
    );
    game->building_count++;

    for (int y = ty; y < ty + BUILDING_FOOTPRINT_H; ++y)
    {
        for (int x = tx; x < tx + BUILDING_FOOTPRINT_W; ++x)
        {
            Map_SetOccupied(&game->map, x, y, true);
        }
    }
}
