#include <stdlib.h>
#include "build_system.h"
#include "../core/building.h"
#include "../core/command.h"

/*
    Build system handles:
    - construction placement/cancel/assist
    - builder assignment and queue chaining
    - building completion
    - training queues and spawn

    Builder movement to construction uses crowd-aware adjacent slot scoring.
*/

static int Build_FindBuilderForBuildRequest(const GameState *game, int owner_id);
static void Build_AssignBuilderToConstructionSite(GameState *game, int builder_id, int building_id, bool queue_if_busy);
static void Build_AssignNextQueuedConstruction(GameState *game, Unit *builder);
static int Build_AssignSelectedBuildersToConstructionSite(GameState *game, int owner_id, int building_id, bool queue_if_busy);
static bool Build_FindSpawnTileForBuilding(const GameState *game, const Building *building, int *out_tx, int *out_ty);
static bool Build_BuildingCanTrainType(const Building *building, UnitType type);
static bool Build_BuildingEnqueueTraining(Building *building, UnitType type);
static bool Build_BuildingDequeueTraining(Building *building, UnitType *out_type);
static bool Build_IsUnitIdleForOrder(const Unit *unit);
static bool Build_IsUnitAdjacentToRect(const Unit *unit, int tx, int ty, int width, int height);
static bool Build_IssueMoveAdjacentToRect(GameState *game, Unit *unit, int tx, int ty, int width, int height);
static void Build_ApplyOwnerCombatTuning(Unit *unit);
static int Build_CountDynamicTileClaims(const GameState *game, const Unit *self, int tx, int ty);

void BuildSystem_HandleBuildRequest(GameState *game)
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

    int builder_id = Build_FindBuilderForBuildRequest(game, owner_id);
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

    Build_AssignSelectedBuildersToConstructionSite(game, owner_id, building->id, game->input.build_queue_append);
    GameState_PushCommandFeedback(game, COMMAND_FEEDBACK_BUILD, tx, ty, -1, 0.8f);
}

void BuildSystem_HandleCancelBuildRequest(GameState *game)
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

    for (int i = 0; i < game->unit_count; ++i)
    {
        Unit *builder = &game->units[i];
        if (!builder->active)
        {
            continue;
        }

        if (builder->target_building_id == building_id)
        {
            builder->task = UNIT_TASK_IDLE;
            builder->target_building_id = -1;
        }

        int write = 0;
        for (int q = 0; q < builder->build_queue_count; ++q)
        {
            if (builder->build_queue[q] == building_id)
            {
                continue;
            }
            builder->build_queue[write++] = builder->build_queue[q];
        }
        builder->build_queue_count = write;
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

void BuildSystem_HandleBuildAssistRequest(GameState *game)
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

    int assigned_count = Build_AssignSelectedBuildersToConstructionSite(game, 0, building_id, false);
    if (assigned_count <= 0)
    {
        return;
    }

    GameState_PushCommandFeedback(game, COMMAND_FEEDBACK_BUILD, building->tx, building->ty, -1, 0.8f);
}

void BuildSystem_HandleRallyOrder(GameState *game)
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

void BuildSystem_HandleTrainRequest(GameState *game)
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
    if (!Build_BuildingCanTrainType(building, train_type))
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
    Build_BuildingEnqueueTraining(building, train_type);
}

void BuildSystem_UpdateConstruction(GameState *game, float dt)
{
    for (int i = 0; i < game->building_count; ++i)
    {
        Building *building = &game->buildings[i];
        if (!building->active || !building->under_construction)
        {
            continue;
        }

        int active_builders = 0;
        for (int u = 0; u < game->unit_count; ++u)
        {
            Unit *builder = &game->units[u];
            if (!builder->active || builder->owner_id != building->owner_id)
            {
                continue;
            }
            if (builder->target_building_id != i ||
                (builder->task != UNIT_TASK_TO_BUILD && builder->task != UNIT_TASK_BUILDING))
            {
                continue;
            }

            if (!Build_IsUnitAdjacentToRect(builder, building->tx, building->ty, building->width, building->height))
            {
                if (Build_IsUnitIdleForOrder(builder))
                {
                    Build_IssueMoveAdjacentToRect(game, builder, building->tx, building->ty, building->width, building->height);
                }
                builder->task = UNIT_TASK_TO_BUILD;
                continue;
            }

            builder->task = UNIT_TASK_BUILDING;
            active_builders++;
        }

        if (active_builders <= 0)
        {
            continue;
        }

        building->build_progress_seconds += dt * active_builders;
        if (building->build_progress_seconds < building->build_time_seconds)
        {
            continue;
        }

        building->build_progress_seconds = building->build_time_seconds;
        building->under_construction = false;
        building->builder_unit_id = -1;
        for (int u = 0; u < game->unit_count; ++u)
        {
            Unit *builder = &game->units[u];
            if (!builder->active || builder->target_building_id != i)
            {
                continue;
            }
            builder->task = UNIT_TASK_IDLE;
            builder->target_building_id = -1;
            Build_AssignNextQueuedConstruction(game, builder);
        }
        GameState_PushCommandFeedback(game, COMMAND_FEEDBACK_BUILD, building->tx, building->ty, -1, 0.8f);
    }
}

void BuildSystem_UpdateTrainingQueues(GameState *game, float dt)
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
            if (!Build_BuildingCanTrainType(building, active_type))
            {
                Build_BuildingDequeueTraining(building, NULL);
                building->training_progress_seconds = 0.0f;
                continue;
            }

            const UnitTemplate *template = Unit_GetTemplate(active_type);
            if (!template || template->train_time_seconds <= 0.0f)
            {
                Build_BuildingDequeueTraining(building, NULL);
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
            bool can_spawn_tile = Build_FindSpawnTileForBuilding(game, building, &spawn_tx, &spawn_ty);
            bool can_spawn_population = GameState_CanSpawnUnitForPlayer(game, building->owner_id, template->population_cost);
            bool can_spawn_unit_cap = game->unit_count < MAX_UNITS;
            if (!can_spawn_tile || !can_spawn_population || !can_spawn_unit_cap)
            {
                building->training_progress_seconds = template->train_time_seconds;
                break;
            }

            Unit *unit = &game->units[game->unit_count];
            Unit_Init(unit, &game->map, spawn_tx, spawn_ty);
            unit->id = game->unit_count;
            unit->owner_id = building->owner_id;
            Unit_ApplyTemplate(unit, active_type);
            Build_ApplyOwnerCombatTuning(unit);
            unit->ai_state = (building->owner_id == 0) ? UNIT_AI_NONE : UNIT_AI_IDLE;
            unit->carry_capacity = game->economy.unit_carry_capacity;
            game->players[building->owner_id].population_used += unit->population_cost;
            game->unit_count++;

            if (building->has_rally_point)
            {
                int rally_resource_id = GameState_FindResourceAt(game, building->rally_tx, building->rally_ty);
                if (rally_resource_id >= 0 && game->resources[rally_resource_id].active)
                {
                    unit->target_resource_id = rally_resource_id;
                    if (unit->carry_amount > 0 &&
                        unit->carry_resource_type != game->resources[rally_resource_id].type)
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
                    if (Build_IsUnitIdleForOrder(unit))
                    {
                        Build_IssueMoveAdjacentToRect(
                            game,
                            unit,
                            game->resources[rally_resource_id].tx,
                            game->resources[rally_resource_id].ty,
                            1,
                            1
                        );
                    }
                }
                else
                {
                    Command_MoveUnit(
                        unit,
                        &game->map,
                        building->rally_tx,
                        building->rally_ty,
                        &game->debug_last_path,
                        game->debug_draw_pathfinding
                    );
                }
            }

            Build_BuildingDequeueTraining(building, NULL);
            building->training_progress_seconds = 0.0f;
        }
    }
}

static int Build_FindBuilderForBuildRequest(const GameState *game, int owner_id)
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

static void Build_AssignBuilderToConstructionSite(GameState *game, int builder_id, int building_id, bool queue_if_busy)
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

    bool has_active_site = builder->target_building_id >= 0 &&
                           builder->target_building_id < game->building_count &&
                           game->buildings[builder->target_building_id].active &&
                           game->buildings[builder->target_building_id].under_construction;
    if (queue_if_busy && has_active_site && builder->target_building_id != building_id)
    {
        if (builder->build_queue_count < MAX_BUILD_QUEUE)
        {
            builder->build_queue[builder->build_queue_count++] = building_id;
            building->builder_unit_id = builder_id;
        }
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

    if (building->builder_unit_id < 0)
    {
        building->builder_unit_id = builder_id;
    }
    builder->task = UNIT_TASK_TO_BUILD;
    builder->target_building_id = building_id;
    builder->target_resource_id = -1;
    builder->target_unit_id = -1;
    builder->gather_timer = 0.0f;

    if (!Build_IsUnitAdjacentToRect(builder, building->tx, building->ty, building->width, building->height))
    {
        Build_IssueMoveAdjacentToRect(game, builder, building->tx, building->ty, building->width, building->height);
    }
    else if (reassigned_to_different_site)
    {
        builder->moving = false;
        builder->movement.count = 0;
        builder->movement.current_index = 0;
    }
}

static int Build_AssignSelectedBuildersToConstructionSite(GameState *game, int owner_id, int building_id, bool queue_if_busy)
{
    int assigned_count = 0;
    for (int i = 0; i < game->unit_count; ++i)
    {
        Unit *unit = &game->units[i];
        if (!unit->active || !unit->selected || unit->owner_id != owner_id)
        {
            continue;
        }
        if (unit->task == UNIT_TASK_TO_ATTACK)
        {
            continue;
        }
        Build_AssignBuilderToConstructionSite(game, i, building_id, queue_if_busy);
        assigned_count++;
    }
    return assigned_count;
}

static void Build_AssignNextQueuedConstruction(GameState *game, Unit *builder)
{
    if (!builder || builder->build_queue_count <= 0)
    {
        return;
    }

    int builder_id = builder->id;
    while (builder->build_queue_count > 0)
    {
        int next_building_id = builder->build_queue[0];
        for (int i = 1; i < builder->build_queue_count; ++i)
        {
            builder->build_queue[i - 1] = builder->build_queue[i];
        }
        builder->build_queue_count--;

        if (next_building_id < 0 || next_building_id >= game->building_count)
        {
            continue;
        }

        Building *next = &game->buildings[next_building_id];
        if (!next->active || !next->under_construction || next->owner_id != builder->owner_id)
        {
            continue;
        }

        Build_AssignBuilderToConstructionSite(game, builder_id, next_building_id, false);
        return;
    }
}

static bool Build_FindSpawnTileForBuilding(const GameState *game, const Building *building, int *out_tx, int *out_ty)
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

static bool Build_BuildingCanTrainType(const Building *building, UnitType type)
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

static bool Build_BuildingEnqueueTraining(Building *building, UnitType type)
{
    if (!building || building->training_queue_count >= BUILDING_TRAIN_QUEUE_MAX)
    {
        return false;
    }

    building->training_queue[building->training_queue_count] = type;
    building->training_queue_count++;
    return true;
}

static bool Build_BuildingDequeueTraining(Building *building, UnitType *out_type)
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

static bool Build_IsUnitIdleForOrder(const Unit *unit)
{
    return !unit->moving &&
           (unit->movement.current_index >= unit->movement.count);
}

static bool Build_IsUnitAdjacentToRect(const Unit *unit, int tx, int ty, int width, int height)
{
    if (unit->tx >= tx && unit->tx < tx + width &&
        unit->ty >= ty && unit->ty < ty + height)
    {
        return false;
    }

    return unit->tx >= tx - 1 && unit->tx <= tx + width &&
           unit->ty >= ty - 1 && unit->ty <= ty + height;
}

static bool Build_IssueMoveAdjacentToRect(GameState *game, Unit *unit, int tx, int ty, int width, int height)
{
    int best_tx = -1;
    int best_ty = -1;
    int best_score = 1000000000;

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

            if (x == unit->tx && y == unit->ty)
            {
                continue;
            }

            if (Map_IsOccupied(&game->map, x, y) && !(x == unit->tx && y == unit->ty))
            {
                continue;
            }

            int dist = abs(unit->tx - x) + abs(unit->ty - y);
            int claims = Build_CountDynamicTileClaims(game, unit, x, y);
            int tie = abs(unit->id - x) + abs((unit->id % MAP_HEIGHT) - y);
            int score = dist * 2048 + claims * 4096 + (tie % 256);
            if (score < best_score)
            {
                best_score = score;
                best_tx = x;
                best_ty = y;
            }
        }
    }

    if (best_tx < 0 || best_ty < 0)
    {
        return false;
    }

    Command_MoveUnit(unit, &game->map, best_tx, best_ty, &game->debug_last_path, game->debug_draw_pathfinding);
    return true;
}

static int Build_CountDynamicTileClaims(const GameState *game, const Unit *self, int tx, int ty)
{
    int claims = 0;
    for (int i = 0; i < game->unit_count; ++i)
    {
        const Unit *other = &game->units[i];
        if (!other->active || other == self)
        {
            continue;
        }
        if (other->tx == tx && other->ty == ty)
        {
            claims += 2;
        }
        if (other->target_tx == tx && other->target_ty == ty)
        {
            claims += 1;
        }
        if (other->movement.count > 0)
        {
            int dst = other->movement.count - 1;
            if (other->movement.tiles[dst][0] == tx && other->movement.tiles[dst][1] == ty)
            {
                claims += 2;
            }
        }
    }
    return claims;
}

static void Build_ApplyOwnerCombatTuning(Unit *unit)
{
    if (unit->owner_id != 1)
    {
        return;
    }

    unit->max_health = 30;
    unit->health = 30;
    unit->attack_damage = 6;
}
