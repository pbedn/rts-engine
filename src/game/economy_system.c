/*
    Worker gather/carry/dropoff loop progression.
*/
#include "economy_system.h"

#include <stdlib.h>
#include "../core/command.h"
#include "interaction_slots.h"

/*
    Economy system drives worker loops:
    TO_RESOURCE -> GATHERING -> TO_DROPOFF -> repeat.

    It does not create commands directly from input; it only advances
    already-assigned worker jobs and repaths when needed.
*/

static int Economy_GatherAmountForType(const GameState *game, int owner_id, ResourceType type);
static void Economy_DepositCarry(GameState *game, Unit *unit);
static int Economy_FindNearestDropoffBuilding(const GameState *game, const Unit *unit);
static void Economy_CancelUnitResourceJob(Unit *unit);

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
        bool has_resource_target = resource_id >= 0 && resource_id < game->resource_count;
        ResourceNode *resource = has_resource_target ? &game->resources[resource_id] : NULL;

        switch (unit->task)
        {
            case UNIT_TASK_TO_RESOURCE:
            {
                if (!has_resource_target)
                {
                    Economy_CancelUnitResourceJob(unit);
                    break;
                }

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

                if (InteractionSlots_IsUnitAdjacentToRect(unit, resource->tx, resource->ty, 1, 1))
                {
                    unit->task = UNIT_TASK_GATHERING;
                    unit->gather_timer = 0.0f;
                    break;
                }

                if (InteractionSlots_IsUnitIdleForOrder(unit))
                {
                    InteractionSlots_IssueMoveAdjacentToRect(game, unit, resource->tx, resource->ty, 1, 1);
                }
                break;
            }
            case UNIT_TASK_GATHERING:
            {
                if (!has_resource_target)
                {
                    Economy_CancelUnitResourceJob(unit);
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

                if (!InteractionSlots_IsUnitAdjacentToRect(unit, resource->tx, resource->ty, 1, 1))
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
                int take = Economy_GatherAmountForType(game, unit->owner_id, resource->type);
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
                    if (has_resource_target && resource->active)
                    {
                        unit->task = UNIT_TASK_TO_RESOURCE;
                    }
                    else
                    {
                        Economy_CancelUnitResourceJob(unit);
                    }
                    break;
                }

                int building_index = -1;
                if (unit->target_building_id >= 0 &&
                    unit->target_building_id < game->building_count &&
                    game->buildings[unit->target_building_id].active)
                {
                    building_index = unit->target_building_id;
                }
                else
                {
                    building_index = Economy_FindNearestDropoffBuilding(game, unit);
                }
                if (building_index < 0)
                {
                    break;
                }

                Building *building = &game->buildings[building_index];
                if (InteractionSlots_IsUnitAdjacentToRect(unit, building->tx, building->ty, building->width, building->height))
                {
                    Economy_DepositCarry(game, unit);
                    unit->target_building_id = -1;

                    if (has_resource_target && resource->active)
                    {
                        unit->task = UNIT_TASK_TO_RESOURCE;
                    }
                    else
                    {
                        Economy_CancelUnitResourceJob(unit);
                    }
                    break;
                }

                if (InteractionSlots_IsUnitIdleForOrder(unit))
                {
                    InteractionSlots_IssueMoveAdjacentToRect(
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

static int Economy_GatherAmountForType(const GameState *game, int owner_id, ResourceType type)
{
    if (type <= RESOURCE_TYPE_NONE || type >= RESOURCE_TYPE_COUNT)
    {
        return 0;
    }

    int configured = game->economy.gather_per_cycle[type];
    int base = configured;
    if (base <= 0)
    {
        switch (type)
        {
            case RESOURCE_TYPE_FOOD: base = RESOURCE_GATHER_PER_CYCLE_FOOD; break;
            case RESOURCE_TYPE_WOOD: base = RESOURCE_GATHER_PER_CYCLE_WOOD; break;
            case RESOURCE_TYPE_STONE: base = RESOURCE_GATHER_PER_CYCLE_STONE; break;
            case RESOURCE_TYPE_GOLD: base = RESOURCE_GATHER_PER_CYCLE_GOLD; break;
            case RESOURCE_TYPE_NONE:
            default:
                base = 0;
                break;
        }
    }

    int bonus = 0;
    if (owner_id >= 0 && owner_id < game->player_count)
    {
        bonus = game->players[owner_id].gather_bonus_per_cycle[type];
    }

    int total = base + bonus;
    if (total < 1)
    {
        total = 1;
    }
    return total;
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
