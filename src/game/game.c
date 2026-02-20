#include <stdlib.h>
#include "../core/gamestate.h"
#include "../input/input.h"
#include "../render/render.h"
#include "../core/command.h"
#include "../core/building.h"
#include "../core/resource.h"

static void Game_ApplySelection(GameState *game);
static bool Game_PointInsideRect(int x, int y, int rx, int ry, int rw, int rh);
static void Game_HandleBuildRequest(GameState *game);
static void Game_HandleGatherOrder(GameState *game);
static void Game_UpdateResourceJobs(GameState *game, float dt);
static bool Game_IsUnitIdleForOrder(const Unit *unit);
static bool Game_IsUnitAdjacentToRect(const Unit *unit, int tx, int ty, int width, int height);
static bool Game_IssueMoveAdjacentToRect(GameState *game, Unit *unit, int tx, int ty, int width, int height);
static int Game_FindNearestDropoffBuilding(const GameState *game, const Unit *unit);
static void Game_CancelUnitResourceJob(Unit *unit);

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
    static const int initial_resources[][3] = {
        {12, 4, 180},
        {14, 10, 180},
        {3, 11, 180}
    };

    Map_Init(&game->map);

    game->unit_count = (int)(sizeof(initial_positions) / sizeof(initial_positions[0]));
    for (int i = 0; i < game->unit_count; ++i)
    {
        Unit_Init(&game->units[i], &game->map, initial_positions[i][0], initial_positions[i][1]);
        game->units[i].id = i;
    }

    game->building_count = 0;
    Building_Init(
        &game->buildings[game->building_count],
        game->building_count,
        1,
        1,
        BUILDING_FOOTPRINT_W,
        BUILDING_FOOTPRINT_H
    );
    for (int y = 1; y < 1 + BUILDING_FOOTPRINT_H; ++y)
    {
        for (int x = 1; x < 1 + BUILDING_FOOTPRINT_W; ++x)
        {
            Map_SetOccupied(&game->map, x, y, true);
        }
    }
    game->building_count++;

    game->resource_count = (int)(sizeof(initial_resources) / sizeof(initial_resources[0]));
    for (int i = 0; i < game->resource_count; ++i)
    {
        int tx = initial_resources[i][0];
        int ty = initial_resources[i][1];
        int amount = initial_resources[i][2];
        Resource_Init(&game->resources[i], i, tx, ty, amount);
        if (game->resources[i].active)
        {
            Map_SetOccupied(&game->map, tx, ty, true);
        }
    }

    game->time = 0.0f;

    game->player_stockpile = 0;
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

    if (game->input.has_gather_order)
    {
        Game_HandleGatherOrder(game);
        game->input.has_gather_order = false;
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

                Game_CancelUnitResourceJob(unit);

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

    Game_UpdateResourceJobs(game, dt);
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

static void Game_HandleGatherOrder(GameState *game)
{
    int resource_id = game->input.gather_resource_id;
    if (resource_id < 0 || resource_id >= game->resource_count)
    {
        return;
    }

    if (!game->resources[resource_id].active)
    {
        return;
    }

    for (int i = 0; i < game->unit_count; ++i)
    {
        Unit *unit = &game->units[i];
        if (!unit->selected)
        {
            continue;
        }

        unit->target_resource_id = resource_id;
        unit->task = UNIT_TASK_TO_RESOURCE;
        unit->gather_timer = 0.0f;

        if (Game_IsUnitIdleForOrder(unit))
        {
            Game_IssueMoveAdjacentToRect(
                game,
                unit,
                game->resources[resource_id].tx,
                game->resources[resource_id].ty,
                1,
                1
            );
        }
    }
}

static void Game_UpdateResourceJobs(GameState *game, float dt)
{
    for (int i = 0; i < game->unit_count; ++i)
    {
        Unit *unit = &game->units[i];

        if (unit->task == UNIT_TASK_IDLE)
        {
            continue;
        }

        int resource_id = unit->target_resource_id;
        if (resource_id < 0 || resource_id >= game->resource_count)
        {
            Game_CancelUnitResourceJob(unit);
            continue;
        }

        ResourceNode *resource = &game->resources[resource_id];

        switch (unit->task)
        {
            case UNIT_TASK_TO_RESOURCE:
            {
                if (!resource->active)
                {
                    if (unit->carry_amount > 0)
                    {
                        unit->task = UNIT_TASK_TO_DROPOFF;
                    }
                    else
                    {
                        Game_CancelUnitResourceJob(unit);
                    }
                    break;
                }

                if (unit->carry_amount >= unit->carry_capacity)
                {
                    unit->task = UNIT_TASK_TO_DROPOFF;
                    break;
                }

                if (Game_IsUnitAdjacentToRect(unit, resource->tx, resource->ty, 1, 1))
                {
                    unit->task = UNIT_TASK_GATHERING;
                    unit->gather_timer = 0.0f;
                    break;
                }

                if (Game_IsUnitIdleForOrder(unit))
                {
                    Game_IssueMoveAdjacentToRect(game, unit, resource->tx, resource->ty, 1, 1);
                }
                break;
            }
            case UNIT_TASK_GATHERING:
            {
                if (!resource->active)
                {
                    if (unit->carry_amount > 0)
                    {
                        unit->task = UNIT_TASK_TO_DROPOFF;
                    }
                    else
                    {
                        Game_CancelUnitResourceJob(unit);
                    }
                    break;
                }

                if (!Game_IsUnitAdjacentToRect(unit, resource->tx, resource->ty, 1, 1))
                {
                    unit->task = UNIT_TASK_TO_RESOURCE;
                    break;
                }

                unit->gather_timer += dt;
                if (unit->gather_timer < RESOURCE_GATHER_CYCLE_SECONDS)
                {
                    break;
                }
                unit->gather_timer = 0.0f;

                int capacity_left = unit->carry_capacity - unit->carry_amount;
                int take = RESOURCE_GATHER_PER_CYCLE;
                if (take > capacity_left)
                {
                    take = capacity_left;
                }
                if (take > resource->amount)
                {
                    take = resource->amount;
                }

                unit->carry_amount += take;
                resource->amount -= take;

                if (resource->amount <= 0)
                {
                    resource->amount = 0;
                    resource->active = false;
                    Map_SetOccupied(&game->map, resource->tx, resource->ty, false);
                }

                if (unit->carry_amount >= unit->carry_capacity || !resource->active)
                {
                    unit->task = UNIT_TASK_TO_DROPOFF;
                }
                break;
            }
            case UNIT_TASK_TO_DROPOFF:
            {
                if (unit->carry_amount <= 0)
                {
                    if (resource->active)
                    {
                        unit->task = UNIT_TASK_TO_RESOURCE;
                    }
                    else
                    {
                        Game_CancelUnitResourceJob(unit);
                    }
                    break;
                }

                int building_index = Game_FindNearestDropoffBuilding(game, unit);
                if (building_index < 0)
                {
                    break;
                }

                Building *building = &game->buildings[building_index];
                if (Game_IsUnitAdjacentToRect(unit, building->tx, building->ty, building->width, building->height))
                {
                    game->player_stockpile += unit->carry_amount;
                    unit->carry_amount = 0;

                    if (resource->active)
                    {
                        unit->task = UNIT_TASK_TO_RESOURCE;
                    }
                    else
                    {
                        Game_CancelUnitResourceJob(unit);
                    }
                    break;
                }

                if (Game_IsUnitIdleForOrder(unit))
                {
                    Game_IssueMoveAdjacentToRect(
                        game,
                        unit,
                        building->tx,
                        building->ty,
                        building->width,
                        building->height
                    );
                }
                break;
            }
            case UNIT_TASK_IDLE:
            default:
                break;
        }
    }
}

static bool Game_IsUnitIdleForOrder(const Unit *unit)
{
    return !unit->moving &&
           (unit->movement.current_index >= unit->movement.count);
}

static bool Game_IsUnitAdjacentToRect(const Unit *unit, int tx, int ty, int width, int height)
{
    if (unit->tx >= tx && unit->tx < tx + width &&
        unit->ty >= ty && unit->ty < ty + height)
    {
        return false;
    }

    return unit->tx >= tx - 1 && unit->tx <= tx + width &&
           unit->ty >= ty - 1 && unit->ty <= ty + height;
}

static bool Game_IssueMoveAdjacentToRect(GameState *game, Unit *unit, int tx, int ty, int width, int height)
{
    int best_tx = -1;
    int best_ty = -1;
    int best_dist = 1000000;

    for (int y = ty - 1; y <= ty + height; ++y)
    {
        for (int x = tx - 1; x <= tx + width; ++x)
        {
            bool border = (x == tx - 1) || (x == tx + width) ||
                          (y == ty - 1) || (y == ty + height);
            if (!border)
            {
                continue;
            }

            if (!Map_IsInside(&game->map, x, y))
            {
                continue;
            }

            if (!Map_IsWalkable(&game->map, x, y))
            {
                continue;
            }

            if (Map_IsOccupied(&game->map, x, y) && !(x == unit->tx && y == unit->ty))
            {
                continue;
            }

            int dist = abs(unit->tx - x) + abs(unit->ty - y);
            if (dist < best_dist)
            {
                best_dist = dist;
                best_tx = x;
                best_ty = y;
            }
        }
    }

    if (best_tx < 0 || best_ty < 0)
    {
        return false;
    }

    Command_MoveUnit(unit, &game->map, best_tx, best_ty, &game->debug_last_path);
    return true;
}

static int Game_FindNearestDropoffBuilding(const GameState *game, const Unit *unit)
{
    int best_index = -1;
    int best_distance = 1000000;

    for (int i = 0; i < game->building_count; ++i)
    {
        const Building *building = &game->buildings[i];
        int center_x = building->tx + building->width / 2;
        int center_y = building->ty + building->height / 2;
        int dist = abs(unit->tx - center_x) + abs(unit->ty - center_y);
        if (dist < best_distance)
        {
            best_distance = dist;
            best_index = i;
        }
    }

    return best_index;
}

static void Game_CancelUnitResourceJob(Unit *unit)
{
    unit->task = UNIT_TASK_IDLE;
    unit->target_resource_id = -1;
    unit->gather_timer = 0.0f;
}
