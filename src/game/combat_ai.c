/*
    Combat target selection and damage application loops.
*/
#include "combat_ai.h"

#include <math.h>
#include <stdlib.h>
#include "../core/command.h"
#include "constants.h"
#include "../data/data_runtime.h"
#include "interaction_slots.h"

/*
    Combat AI has two passes:
    - UpdateAI: pick/refresh targets and chase intent
    - UpdateCombat: apply attacks, cooldowns, and deaths

    Movement to targets uses crowd-aware adjacent slot scoring.
*/

static bool Combat_IsUnitInAttackRange(const Unit *attacker, const Unit *target);
static int Combat_FindClosestEnemyInRange(const GameState *game, const Unit *seeker, int max_range);
static void Combat_HandleUnitDeath(Unit *unit);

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
            const GameRulesData *rules = DataRuntime_GetGameRules();
            int aggro_range = rules ? rules->ai_aggro_range_tiles : AI_AGGRO_RANGE_TILES;
            target_id = Combat_FindClosestEnemyInRange(game, unit, aggro_range);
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
        if (InteractionSlots_IsUnitIdleForOrder(unit))
        {
            InteractionSlots_IssueMoveAdjacentToRect(game, unit, target->tx, target->ty, 1, 1);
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
            if (InteractionSlots_IsUnitIdleForOrder(attacker))
            {
                InteractionSlots_IssueMoveAdjacentToRect(game, attacker, target->tx, target->ty, 1, 1);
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
