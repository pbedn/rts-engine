#include <stdlib.h>
#include <math.h>
#include "combat_ai.h"
#include "../core/command.h"
#include "constants.h"

/*
    Combat AI has two passes:
    - UpdateAI: pick/refresh targets and chase intent
    - UpdateCombat: apply attacks, cooldowns, and deaths

    Movement to targets uses crowd-aware adjacent slot scoring.
*/

static bool Combat_IsUnitIdleForOrder(const Unit *unit);
static bool Combat_IsUnitInAttackRange(const Unit *attacker, const Unit *target);
static int Combat_FindClosestEnemyInRange(const GameState *game, const Unit *seeker, int max_range);
static bool Combat_IssueMoveAdjacentToRect(GameState *game, Unit *unit, int tx, int ty, int width, int height);
static void Combat_HandleUnitDeath(Unit *unit);
static int Combat_CountDynamicTileClaims(const GameState *game, const Unit *self, int tx, int ty);

void CombatAI_UpdateAI(GameState *game)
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
            target_id = Combat_FindClosestEnemyInRange(game, unit, AI_AGGRO_RANGE_TILES);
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

        if (Combat_IsUnitInAttackRange(unit, target))
        {
            unit->ai_state = UNIT_AI_ATTACK;
            unit->task = UNIT_TASK_TO_ATTACK;
            continue;
        }

        unit->ai_state = UNIT_AI_CHASE;
        unit->task = UNIT_TASK_TO_ATTACK;
        if (Combat_IsUnitIdleForOrder(unit))
        {
            Combat_IssueMoveAdjacentToRect(game, unit, target->tx, target->ty, 1, 1);
        }
    }
}

void CombatAI_UpdateCombat(GameState *game)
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

        if (!Combat_IsUnitInAttackRange(attacker, target))
        {
            if (Combat_IsUnitIdleForOrder(attacker))
            {
                Combat_IssueMoveAdjacentToRect(game, attacker, target->tx, target->ty, 1, 1);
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
            Combat_HandleUnitDeath(target);
            attacker->task = UNIT_TASK_IDLE;
            attacker->target_unit_id = -1;
            if (attacker->owner_id != 0)
            {
                attacker->ai_state = UNIT_AI_IDLE;
            }
        }
    }
}

static bool Combat_IsUnitIdleForOrder(const Unit *unit)
{
    return !unit->moving &&
           (unit->movement.current_index >= unit->movement.count);
}

static bool Combat_IsUnitInAttackRange(const Unit *attacker, const Unit *target)
{
    float attacker_cx = attacker->wx + TILE_SIZE * 0.5f;
    float attacker_cy = attacker->wy + TILE_SIZE * 0.5f;
    float target_cx = target->wx + TILE_SIZE * 0.5f;
    float target_cy = target->wy + TILE_SIZE * 0.5f;
    float dx = attacker_cx - target_cx;
    float dy = attacker_cy - target_cy;
    float dist_sq = dx * dx + dy * dy;
    float range_pixels = attacker->attack_range_tiles * (float)TILE_SIZE;

    // Slight buffer reduces chase oscillation around exact boundary.
    float buffer = TILE_SIZE * 0.15f;
    float buffered_range_sq = (range_pixels + buffer) * (range_pixels + buffer);

    if (attacker->attack_range_tiles <= 1)
    {
        return dist_sq <= buffered_range_sq;
    }

    float range_sq = range_pixels * range_pixels;
    return dist_sq <= range_sq;
}

static int Combat_FindClosestEnemyInRange(const GameState *game, const Unit *seeker, int max_range)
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

static bool Combat_IssueMoveAdjacentToRect(GameState *game, Unit *unit, int tx, int ty, int width, int height)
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
            int claims = Combat_CountDynamicTileClaims(game, unit, x, y);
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

static void Combat_HandleUnitDeath(Unit *unit)
{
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

static int Combat_CountDynamicTileClaims(const GameState *game, const Unit *self, int tx, int ty)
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
