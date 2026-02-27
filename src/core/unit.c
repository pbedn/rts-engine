/*
    Unit is a small state machine.

    It separates:
    - Logical tile position (tx, ty)
    - Interpolated render position (wx, wy)

    This allows smooth movement while logic remains grid-based.
*/

#include "unit.h"

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include "map.h"
#include "../data/data_runtime.h"

static bool Unit_StartNextStep(Unit *unit);

static const UnitTemplate UNIT_TEMPLATES_FALLBACK[UNIT_TYPE_COUNT] = {
    {
        .type = UNIT_TYPE_VILLAGER,
        .name = "Villager",
        .population_cost = 1,
        .max_health = UNIT_MAX_HEALTH,
        .attack_damage = UNIT_ATTACK_DAMAGE,
        .attack_range_tiles = UNIT_ATTACK_RANGE_TILES,
        .attack_cooldown_seconds = UNIT_ATTACK_COOLDOWN_SECONDS,
        .train_time_seconds = TRAIN_VILLAGER_TIME_SECONDS,
        .train_cost = { .food = TRAIN_VILLAGER_FOOD_COST, .wood = 0, .stone = 0, .gold = 0 }
    }
};

const UnitTemplate *Unit_GetTemplate(UnitType type)
{
    if (type < 0 || type >= UNIT_TYPE_COUNT)
    {
        return NULL;
    }

    const DataCatalog *catalog = DataRuntime_GetCatalog();
    if (catalog && catalog->has_unit[type])
    {
        return &catalog->units[type];
    }

    return &UNIT_TEMPLATES_FALLBACK[type];
}

const char *Unit_TypeName(UnitType type)
{
    const UnitTemplate *template = Unit_GetTemplate(type);
    return template ? template->name : "Unknown";
}

void Unit_ApplyTemplate(Unit *unit, UnitType type)
{
    const UnitTemplate *template = Unit_GetTemplate(type);
    if (!template)
    {
        return;
    }

    unit->type = template->type;
    unit->population_cost = template->population_cost;
    unit->max_health = template->max_health;
    unit->health = template->max_health;
    unit->attack_damage = template->attack_damage;
    unit->attack_range_tiles = template->attack_range_tiles;
    unit->attack_cooldown_seconds = template->attack_cooldown_seconds;
    unit->attack_cooldown_remaining = 0.0f;
}

void Unit_Init(Unit *unit, Map *map, int tx, int ty)
{
    (void)map;

    unit->active = true;
    unit->type = UNIT_TYPE_VILLAGER;
    unit->owner_id = 0;
    unit->population_cost = 1;
    unit->tx = tx;
    unit->ty = ty;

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
    const GameRulesData *rules = DataRuntime_GetGameRules();
    unit->carry_capacity = rules ? rules->unit_carry_capacity : UNIT_CARRY_CAPACITY;
    unit->carry_resource_type = RESOURCE_TYPE_NONE;

    Unit_ApplyTemplate(unit, UNIT_TYPE_VILLAGER);
    unit->target_unit_id = -1;
    unit->target_building_id = -1;
    unit->ai_state = UNIT_AI_NONE;
    unit->build_queue_count = 0;
    for (int i = 0; i < MAX_BUILD_QUEUE; ++i)
    {
        unit->build_queue[i] = -1;
    }
    unit->last_progress_tx = tx;
    unit->last_progress_ty = ty;
    unit->stuck_seconds = 0.0f;
    unit->stuck_repath_attempts = 0;
    unit->stuck_repath_cooldown_seconds = 0.0f;
    unit->crowd_defer_ticks = 0;
    unit->order_group_id = -1;
    unit->group_leader_id = -1;
    unit->reserved_slot_tx = -1;
    unit->reserved_slot_ty = -1;
    unit->reserved_slot_purpose = SLOT_RESERVATION_NONE;
}

void Unit_Update(Unit *unit, Map *map, float dt)
{
    (void)map;

    if (!unit->active)
        return;

    if (unit->attack_cooldown_remaining > 0.0f)
    {
        unit->attack_cooldown_remaining -= dt;
        if (unit->attack_cooldown_remaining < 0.0f)
            unit->attack_cooldown_remaining = 0.0f;
    }

    if (!unit->moving)
    {
        if (unit->crowd_defer_ticks > 0)
        {
            unit->crowd_defer_ticks--;
            return;
        }
        Unit_StartNextStep(unit);
    }

    // if moving, interpolate toward target tile
    float target_wx = unit->target_tx * TILE_SIZE;
    float target_wy = unit->target_ty * TILE_SIZE;


    float dx = target_wx - unit->wx;
    float dy = target_wy - unit->wy;

    float dist = sqrtf(dx * dx + dy * dy);


    if (dist > 0.0f)
    {
        float step = unit->speed * dt;
        if (dist <= 1.0f)
        {
            step = dist;
        }

        if (step >= dist)
        {
            // Snap to target
            unit->wx = target_wx;
            unit->wy = target_wy;

            // Commit tile position
            unit->tx = unit->target_tx;
            unit->ty = unit->target_ty;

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
