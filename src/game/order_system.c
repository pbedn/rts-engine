#include <stdlib.h>
#include <math.h>
#include "order_system.h"
#include "../core/command.h"
#include "constants.h"
#include "interaction_slots.h"

/*
    Order system translates high-level player intents into unit tasks.

    How it works:
    - selection writes `unit.selected`
    - move/gather/attack assign task + path destination
    - adjacent-target movement picks nearby slots with crowd-aware scoring
*/

static bool Order_PointInsideRect(int x, int y, int rx, int ry, int rw, int rh);
static void Order_CancelUnitResourceJob(Unit *unit);
static bool Order_IsUnitInAttackRange(const Unit *attacker, const Unit *target);

void OrderSystem_ApplySelection(GameState *game)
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
                         Order_PointInsideRect(center_x, center_y, rx, ry, rw, rh);
    }
    game->selected_building_id = -1;
}

void OrderSystem_HandleMoveOrder(GameState *game)
{
    if (!GameState_CanIssueMove(game, game->input.move_tx, game->input.move_ty))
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

        Order_CancelUnitResourceJob(unit);
        unit->task = UNIT_TASK_IDLE;
        unit->target_unit_id = -1;
        unit->target_building_id = -1;

        Command_MoveUnit(
            unit,
            &game->map,
            game->input.move_tx,
            game->input.move_ty,
            &game->debug_last_path,
            game->debug_draw_pathfinding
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

void OrderSystem_HandleGatherOrder(GameState *game)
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

        if (InteractionSlots_IsUnitIdleForOrder(unit))
        {
            InteractionSlots_IssueMoveAdjacentToRect(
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

void OrderSystem_HandleAttackOrder(GameState *game)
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

        Order_CancelUnitResourceJob(unit);
        unit->task = UNIT_TASK_TO_ATTACK;
        unit->target_unit_id = target_id;
        unit->target_building_id = -1;

        if (InteractionSlots_IsUnitIdleForOrder(unit) && !Order_IsUnitInAttackRange(unit, target))
        {
            InteractionSlots_IssueMoveAdjacentToRect(game, unit, target->tx, target->ty, 1, 1);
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

static bool Order_PointInsideRect(int x, int y, int rx, int ry, int rw, int rh)
{
    return x >= rx && x <= (rx + rw) &&
           y >= ry && y <= (ry + rh);
}

static void Order_CancelUnitResourceJob(Unit *unit)
{
    unit->task = UNIT_TASK_IDLE;
    unit->target_resource_id = -1;
    unit->gather_timer = 0.0f;
}

static bool Order_IsUnitInAttackRange(const Unit *attacker, const Unit *target)
{
    float attacker_cx = attacker->wx + TILE_SIZE * 0.5f;
    float attacker_cy = attacker->wy + TILE_SIZE * 0.5f;
    float target_cx = target->wx + TILE_SIZE * 0.5f;
    float target_cy = target->wy + TILE_SIZE * 0.5f;
    float dx = attacker_cx - target_cx;
    float dy = attacker_cy - target_cy;
    float dist_sq = dx * dx + dy * dy;
    float range_pixels = attacker->attack_range_tiles * (float)TILE_SIZE;

    float buffer = TILE_SIZE * 0.15f;
    float buffered_range_sq = (range_pixels + buffer) * (range_pixels + buffer);
    if (attacker->attack_range_tiles <= 1)
    {
        return dist_sq <= buffered_range_sq;
    }

    return dist_sq <= (range_pixels * range_pixels);
}
