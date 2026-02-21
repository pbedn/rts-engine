#include <stdlib.h>
#include <math.h>
#include "../core/gamestate.h"
#include "../input/input.h"
#include "../render/render.h"
#include "../core/command.h"
#include "../core/building.h"
#include "../core/player.h"
#include "../core/resource.h"
#include "balance.h"

static void Game_ApplySelection(GameState *game);
static bool Game_PointInsideRect(int x, int y, int rx, int ry, int rw, int rh);
static void Game_HandleBuildRequest(GameState *game);
static void Game_HandleCancelBuildRequest(GameState *game);
static void Game_HandleBuildAssistRequest(GameState *game);
static void Game_HandleRallyOrder(GameState *game);
static void Game_HandleTrainRequest(GameState *game);
static void Game_HandleGatherOrder(GameState *game);
static void Game_HandleAttackOrder(GameState *game);
static void Game_ApplyUnitSeparation(GameState *game);
static void Game_UpdateConstruction(GameState *game, float dt);
static void Game_UpdateTrainingQueues(GameState *game, float dt);
static void Game_UpdateResourceJobs(GameState *game, float dt);
static void Game_UpdateAI(GameState *game);
static void Game_UpdateCombat(GameState *game);
static bool Game_IsUnitInAttackRange(const Unit *attacker, const Unit *target);
static int Game_FindClosestEnemyInRange(const GameState *game, const Unit *seeker, int max_range);
static void Game_HandleUnitDeath(GameState *game, Unit *unit);
static void Game_ApplyOwnerCombatTuning(Unit *unit);
static int Game_GatherAmountForType(const GameState *game, ResourceType type);
static void Game_DepositCarry(GameState *game, Unit *unit);
static bool Game_IsUnitIdleForOrder(const Unit *unit);
static bool Game_IsUnitAdjacentToRect(const Unit *unit, int tx, int ty, int width, int height);
static bool Game_IssueMoveAdjacentToRect(GameState *game, Unit *unit, int tx, int ty, int width, int height);
static int Game_FindNearestDropoffBuilding(const GameState *game, const Unit *unit);
static void Game_CancelUnitResourceJob(Unit *unit);
static float Game_ClampFloat(float value, float min_value, float max_value);
static int Game_FindBuilderForBuildRequest(const GameState *game, int owner_id);
static void Game_AssignBuilderToConstructionSite(GameState *game, int builder_id, int building_id);
static bool Game_FindSpawnTileForBuilding(const GameState *game, const Building *building, int *out_tx, int *out_ty);
static bool Game_BuildingCanTrainType(const Building *building, UnitType type);
static bool Game_BuildingEnqueueTraining(Building *building, UnitType type);
static bool Game_BuildingDequeueTraining(Building *building, UnitType *out_type);
static void Game_ClearPendingInput(PendingInput *input);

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
        {7, 7},
        {14, 5},
        {14, 7},
        {16, 6}
    };
    static const struct
    {
        int tx;
        int ty;
        int amount;
        ResourceType type;
    } initial_resources[] = {
        {12, 4, 220, RESOURCE_TYPE_WOOD},
        {14, 10, 170, RESOURCE_TYPE_GOLD},
        {3, 11, 260, RESOURCE_TYPE_FOOD},
        {9, 11, 240, RESOURCE_TYPE_STONE}
    };

    Map_Init(&game->map);

    Balance_InitEconomy(game);

    game->player_count = MAX_PLAYERS;
    for (int i = 0; i < game->player_count; ++i)
    {
        Player_Init(&game->players[i], i, STARTING_POP_CAP);
    }

    game->unit_count = 0;
    int initial_unit_count = (int)(sizeof(initial_positions) / sizeof(initial_positions[0]));
    for (int i = 0; i < initial_unit_count; ++i)
    {
        int owner_id = (i < 4) ? 0 : 1;
        if (!GameState_CanSpawnUnitForPlayer(game, owner_id, 1))
        {
            continue;
        }

        Unit *unit = &game->units[game->unit_count];
        Unit_Init(unit, &game->map, initial_positions[i][0], initial_positions[i][1]);
        unit->id = game->unit_count;
        unit->owner_id = owner_id;
        Game_ApplyOwnerCombatTuning(unit);
        unit->ai_state = (owner_id == 0) ? UNIT_AI_NONE : UNIT_AI_IDLE;
        unit->carry_capacity = game->economy.unit_carry_capacity;
        game->players[owner_id].population_used += unit->population_cost;
        game->unit_count++;
    }

    game->building_count = 0;
    Building_Init(
        &game->buildings[game->building_count],
        game->building_count,
        0,
        1,
        1,
        BUILDING_FOOTPRINT_W,
        BUILDING_FOOTPRINT_H,
        BUILDING_POP_CAP_BONUS,
        BUILDING_TYPE_TOWN_CENTER,
        false,
        0.0f,
        -1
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
        int tx = initial_resources[i].tx;
        int ty = initial_resources[i].ty;
        int amount = initial_resources[i].amount;
        ResourceType type = initial_resources[i].type;
        Resource_Init(&game->resources[i], i, tx, ty, amount, type);
        if (game->resources[i].active)
        {
            Map_SetOccupied(&game->map, tx, ty, true);
        }
    }

    game->time = 0.0f;

    game->players[0].stockpile = (ResourceStockpile){ .food = 200, .wood = 200, .stone = 150, .gold = 100 };
    game->players[1].stockpile = (ResourceStockpile){0};
    game->debug_draw_pathfinding = false;
    game->debug_last_path = (Path){0};
    game->build_mode_enabled = false;
    game->selected_build_type = BUILDING_TYPE_HOUSE;
    game->selected_building_id = -1;
    game->command_feedback = (CommandFeedback){0};
    game->selection_box = (SelectionBox){0};
    game->input = (PendingInput){0};
    game->active_scene = SCENE_MATCH;
    GameState_RecalculatePlayers(game);
    GameState_UpdateDefeatStatus(game);
}

void Game_ProcessInput(GameState *game)
{
    // Input modifies simulation state via commands
    Input_Process(game);
}

void Game_Update(GameState *game, float dt)
{
    if (game->active_scene != SCENE_MATCH)
    {
        Game_ClearPendingInput(&game->input);
        game->selection_box.active = false;
        return;
    }

    // Advance global time
    game->time += dt;
    GameState_UpdateCommandFeedback(game, dt);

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

    if (game->input.has_cancel_build_request)
    {
        Game_HandleCancelBuildRequest(game);
        game->input.has_cancel_build_request = false;
    }

    if (game->input.has_build_assist_request)
    {
        Game_HandleBuildAssistRequest(game);
        game->input.has_build_assist_request = false;
    }

    if (game->input.has_rally_order)
    {
        Game_HandleRallyOrder(game);
        game->input.has_rally_order = false;
    }

    if (game->input.has_train_request)
    {
        Game_HandleTrainRequest(game);
        game->input.has_train_request = false;
    }

    if (game->input.has_gather_order)
    {
        Game_HandleGatherOrder(game);
        game->input.has_gather_order = false;
    }

    if (game->input.has_attack_order)
    {
        Game_HandleAttackOrder(game);
        game->input.has_attack_order = false;
    }

    if (game->input.has_move_order)
    {
        if (GameState_CanIssueMove(game, game->input.move_tx, game->input.move_ty))
        {
            for (int i = 0; i < game->unit_count; ++i)
            {
                Unit *unit = &game->units[i];
                if (!unit->active || !unit->selected || unit->owner_id != 0)
                    continue;

                Game_CancelUnitResourceJob(unit);
                unit->task = UNIT_TASK_IDLE;
                unit->target_unit_id = -1;
                unit->target_building_id = -1;

                Command_MoveUnit(
                    unit,
                    &game->map,
                    game->input.move_tx,
                    game->input.move_ty,
                    &game->debug_last_path
                );
            }
            GameState_PushCommandFeedback(
                game,
                COMMAND_FEEDBACK_MOVE,
                game->input.move_tx,
                game->input.move_ty,
                -1,
                0.8f
            );
        }
        game->input.has_move_order = false;
    }

    // Update simulation objects
    for (int i = 0; i < game->unit_count; ++i)
    {
        Unit_Update(&game->units[i], &game->map, dt);
    }

    Game_ApplyUnitSeparation(game);
    Game_UpdateConstruction(game, dt);
    Game_UpdateTrainingQueues(game, dt);
    Game_UpdateResourceJobs(game, dt);
    Game_UpdateAI(game);
    Game_UpdateCombat(game);
    GameState_RecalculatePlayers(game);
    GameState_UpdateDefeatStatus(game);
}

void Game_Render(GameState *game)
{
    // Rendering is delegated to render module
    Render_Draw(game);

    if (game->active_scene == SCENE_MATCH)
    {
        Render_DrawPathDebug(game);
    }
}

void Game_ToggleScene(GameState *game)
{
    if (!game)
    {
        return;
    }

    game->active_scene = (game->active_scene == SCENE_MATCH) ? SCENE_TECH : SCENE_MATCH;
    game->selection_box.active = false;
    Game_ClearPendingInput(&game->input);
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
        int click_tx = (x1 - WORLD_ORIGIN_X) / TILE_SIZE;
        int click_ty = (y1 - WORLD_ORIGIN_Y) / TILE_SIZE;
        bool any_selected = false;
        game->selected_building_id = -1;

        for (int i = 0; i < game->unit_count; ++i)
        {
            Unit *unit = &game->units[i];
            unit->selected = unit->active &&
                             unit->owner_id == 0 &&
                             (unit->tx == click_tx && unit->ty == click_ty);
            any_selected = any_selected || unit->selected;
        }

        if (!any_selected)
        {
            int building_id = GameState_FindBuildingAt(game, click_tx, click_ty, 0, false);
            if (building_id >= 0)
            {
                game->selected_building_id = building_id;
                return;
            }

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
        int center_x = (int)(WORLD_ORIGIN_X + unit->wx + TILE_SIZE / 2);
        int center_y = (int)(WORLD_ORIGIN_Y + unit->wy + TILE_SIZE / 2);
        unit->selected = unit->active &&
                         unit->owner_id == 0 &&
                         Game_PointInsideRect(center_x, center_y, rx, ry, rw, rh);
    }
    game->selected_building_id = -1;
}

static bool Game_PointInsideRect(int x, int y, int rx, int ry, int rw, int rh)
{
    return x >= rx && x <= (rx + rw) &&
           y >= ry && y <= (ry + rh);
}

static void Game_HandleBuildRequest(GameState *game)
{
    const int owner_id = 0;
    const int tx = game->input.build_tx;
    const int ty = game->input.build_ty;
    const BuildingType type = game->input.build_type;
    const BuildingBlueprint *blueprint = Building_GetBlueprint(type);

    if (!blueprint || game->building_count >= MAX_BUILDINGS)
    {
        return;
    }

    if (blueprint->prerequisite_type != BUILDING_PREREQ_NONE &&
        !GameState_HasBuildingType(game, owner_id, (BuildingType)blueprint->prerequisite_type, true))
    {
        return;
    }

    if (!GameState_CanAfford(game, owner_id, &blueprint->cost))
    {
        return;
    }

    if (!GameState_CanPlaceBuilding(game, tx, ty, blueprint->width, blueprint->height))
    {
        return;
    }

    int builder_id = Game_FindBuilderForBuildRequest(game, owner_id);
    if (builder_id < 0)
    {
        return;
    }

    GameState_SpendResources(game, owner_id, &blueprint->cost);

    Building *building = &game->buildings[game->building_count];
    Building_Init(
        building,
        game->building_count,
        owner_id,
        tx,
        ty,
        blueprint->width,
        blueprint->height,
        blueprint->pop_cap_bonus,
        blueprint->type,
        true,
        blueprint->build_time_seconds,
        builder_id
    );
    game->building_count++;

    for (int y = ty; y < ty + blueprint->height; ++y)
    {
        for (int x = tx; x < tx + blueprint->width; ++x)
        {
            Map_SetOccupied(&game->map, x, y, true);
        }
    }

    Game_AssignBuilderToConstructionSite(game, builder_id, building->id);

    GameState_PushCommandFeedback(game, COMMAND_FEEDBACK_BUILD, tx, ty, -1, 0.8f);
}

static void Game_HandleCancelBuildRequest(GameState *game)
{
    int building_id = game->input.cancel_building_id;
    if (building_id < 0 || building_id >= game->building_count)
    {
        return;
    }

    Building *building = &game->buildings[building_id];
    if (!building->active || !building->under_construction || building->owner_id != 0)
    {
        return;
    }

    const BuildingBlueprint *blueprint = Building_GetBlueprint(building->type);
    if (blueprint)
    {
        GameState_RefundResources(game, building->owner_id, &blueprint->cost, 0.7f);
    }

    for (int y = building->ty; y < building->ty + building->height; ++y)
    {
        for (int x = building->tx; x < building->tx + building->width; ++x)
        {
            Map_SetOccupied(&game->map, x, y, false);
        }
    }

    if (building->builder_unit_id >= 0 && building->builder_unit_id < game->unit_count)
    {
        Unit *builder = &game->units[building->builder_unit_id];
        if (builder->active && builder->target_building_id == building_id)
        {
            builder->task = UNIT_TASK_IDLE;
            builder->target_building_id = -1;
        }
    }

    building->active = false;
    building->under_construction = false;
    building->builder_unit_id = -1;
    building->training_queue_count = 0;
    building->training_progress_seconds = 0.0f;
    if (game->selected_building_id == building_id)
    {
        game->selected_building_id = -1;
    }
    GameState_PushCommandFeedback(game, COMMAND_FEEDBACK_BUILD, building->tx, building->ty, -1, 0.6f);
}

static void Game_HandleBuildAssistRequest(GameState *game)
{
    int building_id = game->input.assist_building_id;
    if (building_id < 0 || building_id >= game->building_count)
    {
        return;
    }

    Building *building = &game->buildings[building_id];
    if (!building->active || !building->under_construction || building->owner_id != 0)
    {
        return;
    }

    int builder_id = Game_FindBuilderForBuildRequest(game, 0);
    if (builder_id < 0)
    {
        return;
    }

    Game_AssignBuilderToConstructionSite(game, builder_id, building_id);
    GameState_PushCommandFeedback(game, COMMAND_FEEDBACK_BUILD, building->tx, building->ty, -1, 0.8f);
}

static void Game_HandleRallyOrder(GameState *game)
{
    int building_id = game->input.rally_building_id;
    if (building_id < 0 || building_id >= game->building_count)
    {
        return;
    }

    Building *building = &game->buildings[building_id];
    if (!building->active || building->owner_id != 0)
    {
        return;
    }

    if (!Map_IsInside(&game->map, game->input.rally_tx, game->input.rally_ty))
    {
        return;
    }

    building->has_rally_point = true;
    building->rally_tx = game->input.rally_tx;
    building->rally_ty = game->input.rally_ty;

    GameState_PushCommandFeedback(
        game,
        COMMAND_FEEDBACK_RALLY,
        building->rally_tx,
        building->rally_ty,
        -1,
        0.8f
    );
}

static void Game_HandleTrainRequest(GameState *game)
{
    int building_id = game->input.train_building_id;
    if (building_id < 0 || building_id >= game->building_count)
    {
        return;
    }

    Building *building = &game->buildings[building_id];
    if (!building->active || building->owner_id != 0 || building->under_construction)
    {
        return;
    }

    UnitType train_type = UNIT_TYPE_VILLAGER;
    if (!Game_BuildingCanTrainType(building, train_type))
    {
        return;
    }

    const UnitTemplate *template = Unit_GetTemplate(train_type);
    if (!template)
    {
        return;
    }

    if (building->training_queue_count >= BUILDING_TRAIN_QUEUE_MAX)
    {
        return;
    }

    ResourceStockpile cost = template->train_cost;
    if (!GameState_CanAfford(game, building->owner_id, &cost))
    {
        return;
    }

    if (!GameState_CanSpawnUnitForPlayer(game, building->owner_id, template->population_cost))
    {
        return;
    }

    if (game->unit_count >= MAX_UNITS)
    {
        return;
    }

    GameState_SpendResources(game, building->owner_id, &cost);
    Game_BuildingEnqueueTraining(building, train_type);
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
        if (!unit->active || !unit->selected || unit->owner_id != 0)
        {
            continue;
        }

        unit->target_resource_id = resource_id;
        if (unit->carry_amount > 0 && unit->carry_resource_type != game->resources[resource_id].type)
        {
            unit->task = UNIT_TASK_TO_DROPOFF;
        }
        else
        {
            unit->task = UNIT_TASK_TO_RESOURCE;
        }
        unit->gather_timer = 0.0f;
        unit->target_unit_id = -1;
        unit->target_building_id = -1;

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

    GameState_PushCommandFeedback(
        game,
        COMMAND_FEEDBACK_GATHER,
        game->resources[resource_id].tx,
        game->resources[resource_id].ty,
        -1,
        0.8f
    );
}

static void Game_HandleAttackOrder(GameState *game)
{
    int target_id = game->input.attack_target_unit_id;
    if (target_id < 0 || target_id >= game->unit_count)
    {
        return;
    }

    Unit *target = &game->units[target_id];
    if (!target->active || target->owner_id == 0)
    {
        return;
    }

    for (int i = 0; i < game->unit_count; ++i)
    {
        Unit *unit = &game->units[i];
        if (!unit->active || !unit->selected || unit->owner_id != 0)
        {
            continue;
        }

        Game_CancelUnitResourceJob(unit);
        unit->task = UNIT_TASK_TO_ATTACK;
        unit->target_unit_id = target_id;
        unit->target_building_id = -1;

        if (Game_IsUnitIdleForOrder(unit) && !Game_IsUnitInAttackRange(unit, target))
        {
            Game_IssueMoveAdjacentToRect(game, unit, target->tx, target->ty, 1, 1);
        }
    }

    GameState_PushCommandFeedback(
        game,
        COMMAND_FEEDBACK_ATTACK,
        target->tx,
        target->ty,
        target_id,
        0.8f
    );
}

static void Game_UpdateConstruction(GameState *game, float dt)
{
    for (int i = 0; i < game->building_count; ++i)
    {
        Building *building = &game->buildings[i];
        if (!building->active || !building->under_construction)
        {
            continue;
        }

        int builder_id = building->builder_unit_id;
        if (builder_id < 0 || builder_id >= game->unit_count)
        {
            continue;
        }

        Unit *builder = &game->units[builder_id];
        if (!builder->active)
        {
            building->builder_unit_id = -1;
            continue;
        }

        if (builder->target_building_id != i ||
            (builder->task != UNIT_TASK_TO_BUILD && builder->task != UNIT_TASK_BUILDING))
        {
            continue;
        }

        if (!Game_IsUnitAdjacentToRect(builder, building->tx, building->ty, building->width, building->height))
        {
            if (Game_IsUnitIdleForOrder(builder))
            {
                Game_IssueMoveAdjacentToRect(game, builder, building->tx, building->ty, building->width, building->height);
            }
            builder->task = UNIT_TASK_TO_BUILD;
            continue;
        }

        builder->task = UNIT_TASK_BUILDING;
        building->build_progress_seconds += dt;
        if (building->build_progress_seconds < building->build_time_seconds)
        {
            continue;
        }

        building->build_progress_seconds = building->build_time_seconds;
        building->under_construction = false;
        builder->task = UNIT_TASK_IDLE;
        builder->target_building_id = -1;
        GameState_PushCommandFeedback(game, COMMAND_FEEDBACK_BUILD, building->tx, building->ty, -1, 0.8f);
    }
}

static void Game_UpdateTrainingQueues(GameState *game, float dt)
{
    for (int i = 0; i < game->building_count; ++i)
    {
        Building *building = &game->buildings[i];
        if (!building->active || building->under_construction || building->training_queue_count <= 0)
        {
            continue;
        }

        float remaining_dt = dt;
        while (building->training_queue_count > 0 && remaining_dt > 0.0f)
        {
            UnitType active_type = building->training_queue[0];
            if (!Game_BuildingCanTrainType(building, active_type))
            {
                Game_BuildingDequeueTraining(building, NULL);
                building->training_progress_seconds = 0.0f;
                continue;
            }

            const UnitTemplate *template = Unit_GetTemplate(active_type);
            if (!template || template->train_time_seconds <= 0.0f)
            {
                Game_BuildingDequeueTraining(building, NULL);
                building->training_progress_seconds = 0.0f;
                continue;
            }

            float needed = template->train_time_seconds - building->training_progress_seconds;
            if (needed < 0.0f)
            {
                needed = 0.0f;
            }

            if (remaining_dt < needed)
            {
                building->training_progress_seconds += remaining_dt;
                remaining_dt = 0.0f;
                break;
            }

            building->training_progress_seconds += needed;
            remaining_dt -= needed;

            int spawn_tx = -1;
            int spawn_ty = -1;
            bool can_spawn_tile = Game_FindSpawnTileForBuilding(game, building, &spawn_tx, &spawn_ty);
            bool can_spawn_population = GameState_CanSpawnUnitForPlayer(game, building->owner_id, template->population_cost);
            bool can_spawn_unit_cap = game->unit_count < MAX_UNITS;
            if (!can_spawn_tile || !can_spawn_population || !can_spawn_unit_cap)
            {
                // Keep progress capped so spawn happens immediately when blocker clears.
                building->training_progress_seconds = template->train_time_seconds;
                break;
            }

            Unit *unit = &game->units[game->unit_count];
            Unit_Init(unit, &game->map, spawn_tx, spawn_ty);
            unit->id = game->unit_count;
            unit->owner_id = building->owner_id;
            Unit_ApplyTemplate(unit, active_type);
            Game_ApplyOwnerCombatTuning(unit);
            unit->ai_state = (building->owner_id == 0) ? UNIT_AI_NONE : UNIT_AI_IDLE;
            unit->carry_capacity = game->economy.unit_carry_capacity;
            game->players[building->owner_id].population_used += unit->population_cost;
            game->unit_count++;

            if (building->has_rally_point)
            {
                Command_MoveUnit(
                    unit,
                    &game->map,
                    building->rally_tx,
                    building->rally_ty,
                    &game->debug_last_path
                );
            }

            Game_BuildingDequeueTraining(building, NULL);
            building->training_progress_seconds = 0.0f;
        }
    }
}

static void Game_UpdateResourceJobs(GameState *game, float dt)
{
    for (int i = 0; i < game->unit_count; ++i)
    {
        Unit *unit = &game->units[i];

        if (!unit->active ||
            unit->task == UNIT_TASK_IDLE ||
            unit->task == UNIT_TASK_TO_ATTACK ||
            unit->task == UNIT_TASK_TO_BUILD ||
            unit->task == UNIT_TASK_BUILDING)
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
                if (unit->carry_amount > 0 && unit->carry_resource_type != resource->type)
                {
                    unit->task = UNIT_TASK_TO_DROPOFF;
                    break;
                }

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
                int take = Game_GatherAmountForType(game, resource->type);
                if (take > capacity_left)
                {
                    take = capacity_left;
                }
                if (take > resource->amount)
                {
                    take = resource->amount;
                }

                if (unit->carry_amount <= 0)
                {
                    unit->carry_resource_type = resource->type;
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
                    unit->carry_resource_type = RESOURCE_TYPE_NONE;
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
                    Game_DepositCarry(game, unit);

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
            case UNIT_TASK_TO_ATTACK:
            case UNIT_TASK_TO_BUILD:
            case UNIT_TASK_BUILDING:
            default:
                break;
        }
    }
}

static void Game_UpdateCombat(GameState *game)
{
    for (int i = 0; i < game->unit_count; ++i)
    {
        Unit *attacker = &game->units[i];
        if (!attacker->active || attacker->task != UNIT_TASK_TO_ATTACK)
        {
            continue;
        }

        int target_id = attacker->target_unit_id;
        if (target_id < 0 || target_id >= game->unit_count)
        {
            attacker->task = UNIT_TASK_IDLE;
            attacker->target_unit_id = -1;
            continue;
        }

        Unit *target = &game->units[target_id];
        if (!target->active || target->owner_id == attacker->owner_id)
        {
            attacker->task = UNIT_TASK_IDLE;
            attacker->target_unit_id = -1;
            continue;
        }

        if (!Game_IsUnitInAttackRange(attacker, target))
        {
            if (Game_IsUnitIdleForOrder(attacker))
            {
                Game_IssueMoveAdjacentToRect(game, attacker, target->tx, target->ty, 1, 1);
            }
            continue;
        }

        // Drop any stale chase waypoints once engagement range is reached.
        if (attacker->movement.current_index < attacker->movement.count)
        {
            attacker->movement.count = attacker->movement.current_index;
        }

        if (attacker->attack_cooldown_remaining > 0.0f)
        {
            continue;
        }

        target->health -= attacker->attack_damage;
        attacker->attack_cooldown_remaining = attacker->attack_cooldown_seconds;
        if (target->health <= 0)
        {
            Game_HandleUnitDeath(game, target);
            attacker->task = UNIT_TASK_IDLE;
            attacker->target_unit_id = -1;
            if (attacker->owner_id != 0)
            {
                attacker->ai_state = UNIT_AI_IDLE;
            }
        }
    }
}

static void Game_UpdateAI(GameState *game)
{
    for (int i = 0; i < game->unit_count; ++i)
    {
        Unit *unit = &game->units[i];
        if (!unit->active || unit->owner_id == 0)
        {
            continue;
        }

        int target_id = unit->target_unit_id;
        Unit *target = NULL;
        if (target_id >= 0 && target_id < game->unit_count)
        {
            target = &game->units[target_id];
            if (!target->active || target->owner_id == unit->owner_id)
            {
                target = NULL;
            }
        }

        if (!target)
        {
            target_id = Game_FindClosestEnemyInRange(game, unit, AI_AGGRO_RANGE_TILES);
            if (target_id >= 0)
            {
                target = &game->units[target_id];
                unit->target_unit_id = target_id;
                unit->task = UNIT_TASK_TO_ATTACK;
            }
            else
            {
                unit->target_unit_id = -1;
                unit->task = UNIT_TASK_IDLE;
                unit->ai_state = UNIT_AI_IDLE;
                continue;
            }
        }

        if (Game_IsUnitInAttackRange(unit, target))
        {
            unit->ai_state = UNIT_AI_ATTACK;
            unit->task = UNIT_TASK_TO_ATTACK;
            continue;
        }

        unit->ai_state = UNIT_AI_CHASE;
        unit->task = UNIT_TASK_TO_ATTACK;
        if (Game_IsUnitIdleForOrder(unit))
        {
            Game_IssueMoveAdjacentToRect(game, unit, target->tx, target->ty, 1, 1);
        }
    }
}

static bool Game_IsUnitInAttackRange(const Unit *attacker, const Unit *target)
{
    float attacker_cx = attacker->wx + TILE_SIZE * 0.5f;
    float attacker_cy = attacker->wy + TILE_SIZE * 0.5f;
    float target_cx = target->wx + TILE_SIZE * 0.5f;
    float target_cy = target->wy + TILE_SIZE * 0.5f;
    float dx = attacker_cx - target_cx;
    float dy = attacker_cy - target_cy;
    float dist_sq = dx * dx + dy * dy;
    float range_pixels = attacker->attack_range_tiles * (float)TILE_SIZE;
    float range_sq = range_pixels * range_pixels;

    // Slight buffer reduces chase oscillation around exact boundary.
    float buffer = TILE_SIZE * 0.15f;
    float buffered_range_sq = (range_pixels + buffer) * (range_pixels + buffer);

    if (attacker->attack_range_tiles <= 1)
    {
        return dist_sq <= buffered_range_sq;
    }

    return dist_sq <= range_sq;
}

static int Game_FindClosestEnemyInRange(const GameState *game, const Unit *seeker, int max_range)
{
    int best_index = -1;
    int best_dist = 1000000;

    for (int i = 0; i < game->unit_count; ++i)
    {
        const Unit *candidate = &game->units[i];
        if (!candidate->active || candidate->owner_id == seeker->owner_id)
        {
            continue;
        }

        int dist = abs(seeker->tx - candidate->tx) + abs(seeker->ty - candidate->ty);
        if (dist <= max_range && dist < best_dist)
        {
            best_dist = dist;
            best_index = i;
        }
    }

    return best_index;
}

static void Game_HandleUnitDeath(GameState *game, Unit *unit)
{
    (void)game;

    if (!unit->active)
    {
        return;
    }

    unit->active = false;
    unit->moving = false;
    unit->selected = false;
    unit->task = UNIT_TASK_IDLE;
    unit->ai_state = UNIT_AI_DEAD;
    unit->target_unit_id = -1;
    unit->target_building_id = -1;
    unit->target_resource_id = -1;
    unit->carry_resource_type = RESOURCE_TYPE_NONE;
    unit->carry_amount = 0;
    unit->movement.count = 0;
    unit->movement.current_index = 0;
}

static void Game_ApplyOwnerCombatTuning(Unit *unit)
{
    if (unit->owner_id != 1)
    {
        return;
    }

    // Testing aid: keep enemy villagers weaker so early manual testing is easier.
    unit->max_health = 30;
    unit->health = 30;
    unit->attack_damage = 6;
}

static bool Game_BuildingCanTrainType(const Building *building, UnitType type)
{
    if (!building)
    {
        return false;
    }

    if (building->type == BUILDING_TYPE_TOWN_CENTER && type == UNIT_TYPE_VILLAGER)
    {
        return true;
    }

    return false;
}

static bool Game_BuildingEnqueueTraining(Building *building, UnitType type)
{
    if (!building || building->training_queue_count >= BUILDING_TRAIN_QUEUE_MAX)
    {
        return false;
    }

    building->training_queue[building->training_queue_count] = type;
    building->training_queue_count++;
    return true;
}

static bool Game_BuildingDequeueTraining(Building *building, UnitType *out_type)
{
    if (!building || building->training_queue_count <= 0)
    {
        return false;
    }

    UnitType type = building->training_queue[0];
    for (int i = 1; i < building->training_queue_count; ++i)
    {
        building->training_queue[i - 1] = building->training_queue[i];
    }
    building->training_queue_count--;

    if (out_type)
    {
        *out_type = type;
    }

    return true;
}

static void Game_ClearPendingInput(PendingInput *input)
{
    if (!input)
    {
        return;
    }

    *input = (PendingInput){0};
}

static void Game_ApplyUnitSeparation(GameState *game)
{
    const float min_center_distance = UNIT_COLLISION_RADIUS_PIXELS * 2.0f;
    const float min_center_distance_sq = min_center_distance * min_center_distance;
    const float max_wx = MAP_WIDTH * TILE_SIZE - TILE_SIZE;
    const float max_wy = MAP_HEIGHT * TILE_SIZE - TILE_SIZE;

    for (int i = 0; i < game->unit_count; ++i)
    {
        Unit *a = &game->units[i];
        if (!a->active)
            continue;

        float a_cx = a->wx + TILE_SIZE * 0.5f;
        float a_cy = a->wy + TILE_SIZE * 0.5f;

        for (int j = i + 1; j < game->unit_count; ++j)
        {
            Unit *b = &game->units[j];
            if (!b->active)
                continue;

            float b_cx = b->wx + TILE_SIZE * 0.5f;
            float b_cy = b->wy + TILE_SIZE * 0.5f;

            float dx = b_cx - a_cx;
            float dy = b_cy - a_cy;
            float dist_sq = dx * dx + dy * dy;

            if (dist_sq >= min_center_distance_sq)
            {
                continue;
            }

            // Deterministic fallback axis for near-overlapping centers.
            if (dist_sq < 0.0001f)
            {
                float dir = (a->id < b->id) ? -1.0f : 1.0f;
                dx = dir;
                dy = 0.0f;
                dist_sq = 1.0f;
            }

            float dist = sqrtf(dist_sq);
            float nx = dx / dist;
            float ny = dy / dist;
            float overlap = min_center_distance - dist;
            float push = overlap * 0.5f * UNIT_SEPARATION_STRENGTH;

            a->wx -= nx * push;
            a->wy -= ny * push;
            b->wx += nx * push;
            b->wy += ny * push;

            a->wx = Game_ClampFloat(a->wx, 0.0f, max_wx);
            a->wy = Game_ClampFloat(a->wy, 0.0f, max_wy);
            b->wx = Game_ClampFloat(b->wx, 0.0f, max_wx);
            b->wy = Game_ClampFloat(b->wy, 0.0f, max_wy);

            a_cx = a->wx + TILE_SIZE * 0.5f;
            a_cy = a->wy + TILE_SIZE * 0.5f;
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

            // Never request a path to the unit's current tile; that can cause
            // repeated no-op path queries when chasing diagonally.
            if (x == unit->tx && y == unit->ty)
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

static int Game_FindBuilderForBuildRequest(const GameState *game, int owner_id)
{
    for (int i = 0; i < game->unit_count; ++i)
    {
        const Unit *unit = &game->units[i];
        if (!unit->active || !unit->selected || unit->owner_id != owner_id)
        {
            continue;
        }

        if (unit->task == UNIT_TASK_TO_ATTACK)
        {
            continue;
        }

        return i;
    }

    return -1;
}

static void Game_AssignBuilderToConstructionSite(GameState *game, int builder_id, int building_id)
{
    if (builder_id < 0 || builder_id >= game->unit_count ||
        building_id < 0 || building_id >= game->building_count)
    {
        return;
    }

    Unit *builder = &game->units[builder_id];
    Building *building = &game->buildings[building_id];
    if (!builder->active || !building->active || !building->under_construction)
    {
        return;
    }

    if (builder->target_building_id >= 0 && builder->target_building_id < game->building_count)
    {
        Building *previous = &game->buildings[builder->target_building_id];
        if (previous->active && previous->under_construction && previous->builder_unit_id == builder_id)
        {
            previous->builder_unit_id = -1;
        }
    }

    bool reassigned_to_different_site = (builder->target_building_id != building_id);

    building->builder_unit_id = builder_id;
    builder->task = UNIT_TASK_TO_BUILD;
    builder->target_building_id = building_id;
    builder->target_resource_id = -1;
    builder->target_unit_id = -1;
    builder->gather_timer = 0.0f;

    if (!Game_IsUnitAdjacentToRect(builder, building->tx, building->ty, building->width, building->height))
    {
        Game_IssueMoveAdjacentToRect(game, builder, building->tx, building->ty, building->width, building->height);
    }
    else if (reassigned_to_different_site)
    {
        // If we reassign while the unit is already adjacent, stop stale movement
        // toward the previous site so construction can resume immediately.
        builder->moving = false;
        builder->movement.count = 0;
        builder->movement.current_index = 0;
    }
}

static bool Game_FindSpawnTileForBuilding(const GameState *game, const Building *building, int *out_tx, int *out_ty)
{
    for (int y = building->ty - 1; y <= building->ty + building->height; ++y)
    {
        for (int x = building->tx - 1; x <= building->tx + building->width; ++x)
        {
            bool border = (x == building->tx - 1) || (x == building->tx + building->width) ||
                          (y == building->ty - 1) || (y == building->ty + building->height);
            if (!border)
                continue;

            if (!Map_IsInside(&game->map, x, y))
                continue;

            if (!Map_IsWalkable(&game->map, x, y))
                continue;

            if (Map_IsOccupied(&game->map, x, y))
                continue;

            *out_tx = x;
            *out_ty = y;
            return true;
        }
    }

    return false;
}

static float Game_ClampFloat(float value, float min_value, float max_value)
{
    if (value < min_value)
        return min_value;
    if (value > max_value)
        return max_value;
    return value;
}

static int Game_GatherAmountForType(const GameState *game, ResourceType type)
{
    if (type <= RESOURCE_TYPE_NONE || type >= RESOURCE_TYPE_COUNT)
    {
        return 0;
    }

    int configured = game->economy.gather_per_cycle[type];
    if (configured > 0)
    {
        return configured;
    }

    switch (type)
    {
        case RESOURCE_TYPE_FOOD: return RESOURCE_GATHER_PER_CYCLE_FOOD;
        case RESOURCE_TYPE_WOOD: return RESOURCE_GATHER_PER_CYCLE_WOOD;
        case RESOURCE_TYPE_STONE: return RESOURCE_GATHER_PER_CYCLE_STONE;
        case RESOURCE_TYPE_GOLD: return RESOURCE_GATHER_PER_CYCLE_GOLD;
        case RESOURCE_TYPE_NONE:
        default:
            return 0;
    }
}

static void Game_DepositCarry(GameState *game, Unit *unit)
{
    if (unit->carry_amount <= 0)
    {
        unit->carry_amount = 0;
        unit->carry_resource_type = RESOURCE_TYPE_NONE;
        return;
    }

    if (unit->owner_id < 0 || unit->owner_id >= game->player_count)
    {
        unit->carry_amount = 0;
        unit->carry_resource_type = RESOURCE_TYPE_NONE;
        return;
    }

    switch (unit->carry_resource_type)
    {
        case RESOURCE_TYPE_FOOD:
            game->players[unit->owner_id].stockpile.food += unit->carry_amount;
            break;
        case RESOURCE_TYPE_WOOD:
            game->players[unit->owner_id].stockpile.wood += unit->carry_amount;
            break;
        case RESOURCE_TYPE_STONE:
            game->players[unit->owner_id].stockpile.stone += unit->carry_amount;
            break;
        case RESOURCE_TYPE_GOLD:
            game->players[unit->owner_id].stockpile.gold += unit->carry_amount;
            break;
        case RESOURCE_TYPE_NONE:
        default:
            break;
    }

    unit->carry_amount = 0;
    unit->carry_resource_type = RESOURCE_TYPE_NONE;
}
