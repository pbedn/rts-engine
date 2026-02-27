/*
    Player order translation to concrete unit task updates.
*/
#include "order_system.h"

#include <math.h>
#include <stdlib.h>
#include "../core/command.h"
#include "../core/coords.h"
#include "../core/preview_projection.h"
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
static MapProjectionMode Order_GetSelectionProjection(const GameState *game);
static Vector2 Order_ScreenToTileForSelection(const GameState *game, int sx, int sy);
static Vector2 Order_UnitCenterForSelection(const GameState *game, const Unit *unit);
static int Order_FindOwnUnitByScreenClick(const GameState *game, int sx, int sy);
static void Order_CancelUnitResourceJob(Unit *unit);
static bool Order_IsUnitInAttackRange(const Unit *attacker, const Unit *target);
static int Order_CollectSelectedOwnUnitsSorted(const GameState *game, int out_unit_indices[MAX_UNITS]);
static int Order_NextGroupId(GameState *game);
static bool Order_SelectFormationDestination(
    const GameState *game,
    const Unit *unit,
    int base_tx,
    int base_ty,
    const int claimed[MAX_UNITS][2],
    int claimed_count,
    int *out_tx,
    int *out_ty
);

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
        int click_unit_id = Order_FindOwnUnitByScreenClick(game, x1, y1);
        Vector2 click_tile = Order_ScreenToTileForSelection(game, x1, y1);
        int click_tx = (int)click_tile.x;
        int click_ty = (int)click_tile.y;
        bool any_selected = false;
        game->selected_building_id = -1;

        for (int i = 0; i < game->unit_count; ++i)
        {
            Unit *unit = &game->units[i];
            unit->selected = unit->active && unit->owner_id == 0 &&
                             ((click_unit_id >= 0 && unit->id == click_unit_id) ||
                              (click_unit_id < 0 && unit->tx == click_tx && unit->ty == click_ty));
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
        Vector2 center = Order_UnitCenterForSelection(game, unit);
        int center_x = (int)center.x;
        int center_y = (int)center.y;
        unit->selected = unit->active &&
                         unit->owner_id == 0 &&
                         Order_PointInsideRect(center_x, center_y, rx, ry, rw, rh);
    }
    game->selected_building_id = -1;
}

static MapProjectionMode Order_GetSelectionProjection(const GameState *game)
{
    if (game && game->render_preview_isometric)
    {
        return MAP_PROJECTION_ISOMETRIC_DIAMOND;
    }
    return MAP_PROJECTION_ORTHOGRAPHIC;
}

static Vector2 Order_ScreenToTileForSelection(const GameState *game, int sx, int sy)
{
    Vector2 world = {(float)sx, (float)sy};
    if (game)
    {
        world = WorldCamera_VirtualToWorld(&game->world_camera, world);
    }

    MapProjectionMode projection = Order_GetSelectionProjection(game);
    if (projection == MAP_PROJECTION_ISOMETRIC_DIAMOND)
    {
        Vector2 off = PreviewProjection_GetIsoOffset(&game->map);
        world.x -= off.x;
        world.y -= off.y;
    }
    return Map_WorldToTileProjected(world.x, world.y, projection);
}

static Vector2 Order_UnitCenterForSelection(const GameState *game, const Unit *unit)
{
    Vector2 center = {0};
    if (!unit)
    {
        return center;
    }

    if (Order_GetSelectionProjection(game) == MAP_PROJECTION_ISOMETRIC_DIAMOND)
    {
        float gx = (unit->wx + TILE_SIZE * 0.5f) / (float)TILE_SIZE;
        float gy = (unit->wy + TILE_SIZE * 0.5f) / (float)TILE_SIZE;
        Vector2 off = PreviewProjection_GetIsoOffset(&game->map);
        center.x = (float)WORLD_ORIGIN_X + off.x + (gx - gy) * (float)TILE_SIZE;
        center.y = (float)WORLD_ORIGIN_Y + off.y + (gx + gy) * (TILE_SIZE * 0.5f);
        return WorldCamera_WorldToVirtual(&game->world_camera, center);
    }

    center.x = WORLD_ORIGIN_X + unit->wx + TILE_SIZE * 0.5f;
    center.y = WORLD_ORIGIN_Y + unit->wy + TILE_SIZE * 0.5f;
    return WorldCamera_WorldToVirtual(&game->world_camera, center);
}

static int Order_FindOwnUnitByScreenClick(const GameState *game, int sx, int sy)
{
    if (!game)
    {
        return -1;
    }
    if (Order_GetSelectionProjection(game) != MAP_PROJECTION_ISOMETRIC_DIAMOND)
    {
        return -1;
    }

    const float radius = TILE_SIZE * 0.55f;
    const float radius_sq = radius * radius;
    int best_unit_id = -1;
    float best_dist_sq = radius_sq;

    for (int i = 0; i < game->unit_count; ++i)
    {
        const Unit *unit = &game->units[i];
        if (!unit->active || unit->owner_id != 0)
        {
            continue;
        }

        Vector2 center = Order_UnitCenterForSelection(game, unit);
        float dx = center.x - (float)sx;
        float dy = center.y - (float)sy;
        float dist_sq = dx * dx + dy * dy;
        if (dist_sq <= best_dist_sq)
        {
            best_dist_sq = dist_sq;
            best_unit_id = unit->id;
        }
    }

    return best_unit_id;
}

void OrderSystem_HandleMoveOrder(GameState *game)
{
    if (!GameState_CanIssueMove(game, game->input.move_tx, game->input.move_ty))
    {
        return;
    }

    int selected_unit_indices[MAX_UNITS] = {0};
    int selected_count = Order_CollectSelectedOwnUnitsSorted(game, selected_unit_indices);
    if (selected_count <= 0)
    {
        return;
    }

    int group_id = Order_NextGroupId(game);
    int leader_unit_id = game->units[selected_unit_indices[0]].id;
    int claimed[MAX_UNITS][2] = {{0}};
    int claimed_count = 0;

    for (int rank = 0; rank < selected_count; ++rank)
    {
        Unit *unit = &game->units[selected_unit_indices[rank]];
        int target_tx = game->input.move_tx;
        int target_ty = game->input.move_ty;

        Order_CancelUnitResourceJob(unit);
        unit->task = UNIT_TASK_IDLE;
        unit->target_unit_id = -1;
        unit->target_building_id = -1;
        unit->order_group_id = group_id;
        unit->group_leader_id = leader_unit_id;

        if (rank > 0)
        {
            if (!Order_SelectFormationDestination(
                game,
                unit,
                game->input.move_tx,
                game->input.move_ty,
                claimed,
                claimed_count,
                &target_tx,
                &target_ty
            ))
            {
                target_tx = game->input.move_tx;
                target_ty = game->input.move_ty;
            }
        }

        Command_MoveUnit(
            unit,
            &game->map,
            target_tx,
            target_ty,
            &game->debug_last_path,
            game->debug_draw_pathfinding
        );

        if (claimed_count < MAX_UNITS)
        {
            claimed[claimed_count][0] = target_tx;
            claimed[claimed_count][1] = target_ty;
            claimed_count++;
        }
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

        unit->order_group_id = -1;
        unit->group_leader_id = -1;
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

void OrderSystem_HandleDropoffOrder(GameState *game)
{
    int building_id = game->input.dropoff_building_id;
    if (building_id < 0 || building_id >= game->building_count)
    {
        return;
    }

    Building *building = &game->buildings[building_id];
    if (!building->active || building->owner_id != 0)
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

        if (unit->carry_amount <= 0)
        {
            continue;
        }

        unit->order_group_id = -1;
        unit->group_leader_id = -1;
        unit->task = UNIT_TASK_TO_DROPOFF;
        unit->target_unit_id = -1;
        unit->target_building_id = building_id;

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
    }

    GameState_PushCommandFeedback(
        game,
        COMMAND_FEEDBACK_RALLY,
        building->tx,
        building->ty,
        -1,
        0.7f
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

        unit->order_group_id = -1;
        unit->group_leader_id = -1;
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

static int Order_CollectSelectedOwnUnitsSorted(const GameState *game, int out_unit_indices[MAX_UNITS])
{
    int count = 0;
    for (int i = 0; i < game->unit_count && count < MAX_UNITS; ++i)
    {
        const Unit *unit = &game->units[i];
        if (!unit->active || !unit->selected || unit->owner_id != 0)
        {
            continue;
        }

        out_unit_indices[count++] = i;
    }

    for (int i = 1; i < count; ++i)
    {
        int key = out_unit_indices[i];
        int j = i - 1;
        while (j >= 0 && game->units[out_unit_indices[j]].id > game->units[key].id)
        {
            out_unit_indices[j + 1] = out_unit_indices[j];
            j--;
        }
        out_unit_indices[j + 1] = key;
    }

    return count;
}

static int Order_NextGroupId(GameState *game)
{
    int id = game->next_order_group_id;
    game->next_order_group_id++;
    if (game->next_order_group_id < 1 || game->next_order_group_id > 1000000000)
    {
        game->next_order_group_id = 1;
    }
    return id;
}

static bool Order_SelectFormationDestination(
    const GameState *game,
    const Unit *unit,
    int base_tx,
    int base_ty,
    const int claimed[MAX_UNITS][2],
    int claimed_count,
    int *out_tx,
    int *out_ty
)
{
    int best_tx = -1;
    int best_ty = -1;
    int best_score = 1000000000;

    // Search a small diamond around leader destination to spread followers.
    for (int ring = 1; ring <= 4; ++ring)
    {
        for (int dx = -ring; dx <= ring; ++dx)
        {
            int abs_dx = dx < 0 ? -dx : dx;
            int dy = ring - abs_dx;
            for (int sign = -1; sign <= 1; sign += 2)
            {
                if (dy == 0 && sign == 1)
                {
                    continue;
                }

                int tx = base_tx + dx;
                int ty = base_ty + dy * sign;
                if (!Map_IsInside(&game->map, tx, ty) || !Map_IsWalkableNow(&game->map, tx, ty))
                {
                    continue;
                }

                bool already_claimed = false;
                for (int i = 0; i < claimed_count; ++i)
                {
                    if (claimed[i][0] == tx && claimed[i][1] == ty)
                    {
                        already_claimed = true;
                        break;
                    }
                }
                if (already_claimed)
                {
                    continue;
                }

                int from_unit = abs(unit->tx - tx) + abs(unit->ty - ty);
                int tie = abs(tx * 31 + ty * 17 + unit->id) % 256;
                int score = ring * 4096 + from_unit * 64 + tie;
                if (score < best_score)
                {
                    best_score = score;
                    best_tx = tx;
                    best_ty = ty;
                }
            }
        }
    }

    if (best_tx < 0 || best_ty < 0)
    {
        return false;
    }

    *out_tx = best_tx;
    *out_ty = best_ty;
    return true;
}
