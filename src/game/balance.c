/*
    Economy tuning initialization and debug hotkey overrides.
*/
#include "balance.h"

#include <stddef.h>
#include "constants.h"
#include "../data/data_runtime.h"
#include "raylib.h"

static int *Balance_GatherRateSlot(EconomyTuning *economy, ResourceType type);

void Balance_InitEconomy(GameState *game)
{
    game->economy = (EconomyTuning){0};
    const GameRulesData *rules = DataRuntime_GetGameRules();
    if (rules)
    {
        game->economy.unit_carry_capacity = rules->unit_carry_capacity;
        game->economy.gather_per_cycle[RESOURCE_TYPE_FOOD] = rules->gather_per_cycle[RESOURCE_TYPE_FOOD];
        game->economy.gather_per_cycle[RESOURCE_TYPE_WOOD] = rules->gather_per_cycle[RESOURCE_TYPE_WOOD];
        game->economy.gather_per_cycle[RESOURCE_TYPE_STONE] = rules->gather_per_cycle[RESOURCE_TYPE_STONE];
        game->economy.gather_per_cycle[RESOURCE_TYPE_GOLD] = rules->gather_per_cycle[RESOURCE_TYPE_GOLD];
    }
    else
    {
        game->economy.unit_carry_capacity = UNIT_CARRY_CAPACITY;
        game->economy.gather_per_cycle[RESOURCE_TYPE_FOOD] = RESOURCE_GATHER_PER_CYCLE_FOOD;
        game->economy.gather_per_cycle[RESOURCE_TYPE_WOOD] = RESOURCE_GATHER_PER_CYCLE_WOOD;
        game->economy.gather_per_cycle[RESOURCE_TYPE_STONE] = RESOURCE_GATHER_PER_CYCLE_STONE;
        game->economy.gather_per_cycle[RESOURCE_TYPE_GOLD] = RESOURCE_GATHER_PER_CYCLE_GOLD;
    }
    game->debug_show_tuning = false;
    game->debug_tuning_resource_type = RESOURCE_TYPE_WOOD;
}

void Balance_ProcessDebugHotkeys(GameState *game)
{
    if (!game->debug_draw_pathfinding)
    {
        game->debug_show_tuning = false;
        return;
    }

    if (IsKeyPressed(KEY_F3))
    {
        game->debug_show_tuning = !game->debug_show_tuning;
    }

    if (IsKeyPressed(KEY_ONE))
        game->debug_tuning_resource_type = RESOURCE_TYPE_FOOD;
    if (IsKeyPressed(KEY_TWO))
        game->debug_tuning_resource_type = RESOURCE_TYPE_WOOD;
    if (IsKeyPressed(KEY_THREE))
        game->debug_tuning_resource_type = RESOURCE_TYPE_STONE;
    if (IsKeyPressed(KEY_FOUR))
        game->debug_tuning_resource_type = RESOURCE_TYPE_GOLD;

    int *rate = Balance_GatherRateSlot(&game->economy, game->debug_tuning_resource_type);
    if (rate)
    {
        if (IsKeyPressed(KEY_EQUAL))
            (*rate)++;
        if (IsKeyPressed(KEY_MINUS))
            (*rate)--;

        if (*rate < 1)
            *rate = 1;
        if (*rate > 99)
            *rate = 99;
    }

    bool capacity_changed = false;
    if (IsKeyPressed(KEY_RIGHT_BRACKET))
    {
        game->economy.unit_carry_capacity++;
        capacity_changed = true;
    }
    if (IsKeyPressed(KEY_LEFT_BRACKET))
    {
        game->economy.unit_carry_capacity--;
        capacity_changed = true;
    }

    if (game->economy.unit_carry_capacity < 1)
        game->economy.unit_carry_capacity = 1;
    if (game->economy.unit_carry_capacity > 200)
        game->economy.unit_carry_capacity = 200;

    if (capacity_changed)
    {
        for (int i = 0; i < game->unit_count; ++i)
        {
            game->units[i].carry_capacity = game->economy.unit_carry_capacity;
        }
    }
}

static int *Balance_GatherRateSlot(EconomyTuning *economy, ResourceType type)
{
    if (type <= RESOURCE_TYPE_NONE || type >= RESOURCE_TYPE_COUNT)
        return NULL;

    return &economy->gather_per_cycle[type];
}
