#include <stdlib.h>
#include "economy_system.h"
#include "../core/command.h"

/*
    Economy system drives worker loops:
    TO_RESOURCE -> GATHERING -> TO_DROPOFF -> repeat.

    It does not create commands directly from input; it only advances
    already-assigned worker jobs and repaths when needed.
*/

static int Economy_GatherAmountForType(const GameState *game, ResourceType type);
static void Economy_DepositCarry(GameState *game, Unit *unit);
static bool Economy_IsUnitIdleForOrder(const Unit *unit);
static bool Economy_IsUnitAdjacentToRect(const Unit *unit, int tx, int ty, int width, int height);
static bool Economy_IssueMoveAdjacentToRect(GameState *game, Unit *unit, int tx, int ty, int width, int height);
static int Economy_FindNearestDropoffBuilding(const GameState *game, const Unit *unit);
static void Economy_CancelUnitResourceJob(Unit *unit);
static int Economy_CountDynamicTileClaims(const GameState *game, const Unit *self, int tx, int ty);

void EconomySystem_UpdateResourceJobs(GameState *game, float dt)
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
            Economy_CancelUnitResourceJob(unit);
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
                        Economy_CancelUnitResourceJob(unit);
                    }
                    break;
                }

                if (unit->carry_amount >= unit->carry_capacity)
                {
                    unit->task = UNIT_TASK_TO_DROPOFF;
                    break;
                }

                if (Economy_IsUnitAdjacentToRect(unit, resource->tx, resource->ty, 1, 1))
                {
                    unit->task = UNIT_TASK_GATHERING;
                    unit->gather_timer = 0.0f;
                    break;
                }

                if (Economy_IsUnitIdleForOrder(unit))
                {
                    Economy_IssueMoveAdjacentToRect(game, unit, resource->tx, resource->ty, 1, 1);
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
                        Economy_CancelUnitResourceJob(unit);
                    }
                    break;
                }

                if (!Economy_IsUnitAdjacentToRect(unit, resource->tx, resource->ty, 1, 1))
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
                int take = Economy_GatherAmountForType(game, resource->type);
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
                        Economy_CancelUnitResourceJob(unit);
                    }
                    break;
                }

                int building_index = Economy_FindNearestDropoffBuilding(game, unit);
                if (building_index < 0)
                {
                    break;
                }

                Building *building = &game->buildings[building_index];
                if (Economy_IsUnitAdjacentToRect(unit, building->tx, building->ty, building->width, building->height))
                {
                    Economy_DepositCarry(game, unit);

                    if (resource->active)
                    {
                        unit->task = UNIT_TASK_TO_RESOURCE;
                    }
                    else
                    {
                        Economy_CancelUnitResourceJob(unit);
                    }
                    break;
                }

                if (Economy_IsUnitIdleForOrder(unit))
                {
                    Economy_IssueMoveAdjacentToRect(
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

static int Economy_GatherAmountForType(const GameState *game, ResourceType type)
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

static void Economy_DepositCarry(GameState *game, Unit *unit)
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

static bool Economy_IsUnitIdleForOrder(const Unit *unit)
{
    return !unit->moving &&
           (unit->movement.current_index >= unit->movement.count);
}

static bool Economy_IsUnitAdjacentToRect(const Unit *unit, int tx, int ty, int width, int height)
{
    if (unit->tx >= tx && unit->tx < tx + width &&
        unit->ty >= ty && unit->ty < ty + height)
    {
        return false;
    }

    return unit->tx >= tx - 1 && unit->tx <= tx + width &&
           unit->ty >= ty - 1 && unit->ty <= ty + height;
}

static bool Economy_IssueMoveAdjacentToRect(GameState *game, Unit *unit, int tx, int ty, int width, int height)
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
            int claims = Economy_CountDynamicTileClaims(game, unit, x, y);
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

static int Economy_FindNearestDropoffBuilding(const GameState *game, const Unit *unit)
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

static void Economy_CancelUnitResourceJob(Unit *unit)
{
    unit->task = UNIT_TASK_IDLE;
    unit->target_resource_id = -1;
    unit->gather_timer = 0.0f;
}

static int Economy_CountDynamicTileClaims(const GameState *game, const Unit *self, int tx, int ty)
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
