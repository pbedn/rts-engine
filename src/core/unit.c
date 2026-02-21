/*
    Unit is a small state machine.

    It separates:
    - Logical tile position (tx, ty)
    - Interpolated render position (wx, wy)

    This allows smooth movement while logic remains grid-based.
*/

#include <stdbool.h>
#include <math.h>
#include "unit.h"
#include "map.h"

static bool Unit_StartNextStep(Unit *unit);


void Unit_Init(Unit *unit, Map *map, int tx, int ty)
{
    unit->active = true;
    unit->owner_id = 0;
    unit->population_cost = 1;
    unit->tx = tx;
    unit->ty = ty;

    Map_SetOccupied(map, tx, ty, true);

    // Start world position aligned with tile
    unit->wx = tx * TILE_SIZE;
    unit->wy = ty * TILE_SIZE;

    // Target initially same as current position
    unit->target_tx = tx;
    unit->target_ty = ty;

    unit->speed = 150.0f;   // Pixels per second
    unit->moving = false;
    unit->selected = false;

    unit->movement.count = 0;
    unit->movement.current_index = 0;

    unit->task = UNIT_TASK_IDLE;
    unit->target_resource_id = -1;
    unit->gather_timer = 0.0f;
    unit->carry_amount = 0;
    unit->carry_capacity = UNIT_CARRY_CAPACITY;
    unit->carry_resource_type = RESOURCE_TYPE_NONE;

    unit->health = UNIT_MAX_HEALTH;
    unit->max_health = UNIT_MAX_HEALTH;
    unit->attack_damage = UNIT_ATTACK_DAMAGE;
    unit->attack_range_tiles = UNIT_ATTACK_RANGE_TILES;
    unit->attack_cooldown_seconds = UNIT_ATTACK_COOLDOWN_SECONDS;
    unit->attack_cooldown_remaining = 0.0f;
    unit->target_unit_id = -1;
    unit->ai_state = UNIT_AI_NONE;
}

void Unit_Update(Unit *unit, Map *map, float dt)
{
    if (!unit->active)
        return;

    if (unit->attack_cooldown_remaining > 0.0f)
    {
        unit->attack_cooldown_remaining -= dt;
        if (unit->attack_cooldown_remaining < 0.0f)
            unit->attack_cooldown_remaining = 0.0f;
    }

    if (!unit->moving)
        Unit_StartNextStep(unit);

    // if moving, interpolate toward target tile
    float target_wx = unit->target_tx * TILE_SIZE;
    float target_wy = unit->target_ty * TILE_SIZE;


    float dx = target_wx - unit->wx;
    float dy = target_wy - unit->wy;

    float dist = sqrtf(dx * dx + dy * dy);


    if (dist > 0.0f)
    {
        float step = unit->speed * dt;

        if (step >= dist)
        {
            // Snap to target
            unit->wx = target_wx;
            unit->wy = target_wy;

            Map_SetOccupied(map, unit->tx, unit->ty, false);
            // Commit tile position
            unit->tx = unit->target_tx;
            unit->ty = unit->target_ty;
            Map_SetOccupied(map, unit->tx, unit->ty, true);

            unit->moving = false;

            // Advance movement queue
            unit->movement.current_index++;
        }
        else
        {
            // Normalize direction
            float dir_x = dx / dist;
            float dir_y = dy / dist;

            // Move toward target using frame time
            unit->wx += dir_x * step;
            unit->wy += dir_y * step;
        }
    }
}

// Starts movement toward the next tile in the queue if available
// Returns true if movement started, false otherwise
static bool Unit_StartNextStep(Unit *unit)
{
    if (unit->movement.current_index >= unit->movement.count)
        return false;

    int next_tx = unit->movement.tiles[unit->movement.current_index][0];
    int next_ty = unit->movement.tiles[unit->movement.current_index][1];

    unit->target_tx = next_tx;
    unit->target_ty = next_ty;

    unit->moving = true;

    return true;
}
