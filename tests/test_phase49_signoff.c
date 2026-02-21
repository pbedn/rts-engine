#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

#include "../src/game/game.h"
#include "../src/core/command.h"

typedef struct
{
    int target_tx;
    int target_ty;
} UnitTarget;

static void setup_corridor_crossing_scenario(GameState *game, UnitTarget targets[10]);
static bool all_units_reached_targets(const GameState *game, const UnitTarget targets[10]);
static void run_corridor_scenario(uint64_t *out_checksum, int *out_completion_frame);

static void test_corridor_crossing_completes_with_bounded_progress(void)
{
    uint64_t checksum = 0;
    int completion_frame = -1;
    run_corridor_scenario(&checksum, &completion_frame);

    assert(checksum != 0);
    assert(completion_frame >= 0);
    assert(completion_frame < 1700);
}

static void test_corridor_crossing_is_deterministic_across_runs(void)
{
    uint64_t checksum_a = 0;
    uint64_t checksum_b = 0;
    int completion_a = -1;
    int completion_b = -1;

    run_corridor_scenario(&checksum_a, &completion_a);
    run_corridor_scenario(&checksum_b, &completion_b);

    assert(checksum_a == checksum_b);
    assert(completion_a == completion_b);
}

static void setup_corridor_crossing_scenario(GameState *game, UnitTarget targets[10])
{
    Map_Init(&game->map);
    Map_ClearRuntimeBlockers(&game->map);
    game->resource_count = 0;
    game->building_count = 0;
    game->selected_building_id = -1;
    game->input = (PendingInput){0};

    // Build a 5-tile-high walkable corridor to force opposite-direction crossing.
    for (int y = 0; y < MAP_HEIGHT; ++y)
    {
        for (int x = 0; x < MAP_WIDTH; ++x)
        {
            Map_SetTerrainFlags(&game->map, x, y, 0);
            Map_SetMoveCost(&game->map, x, y, 1);
        }
    }
    for (int y = 7; y <= 11; ++y)
    {
        for (int x = 5; x <= 45; ++x)
        {
            Map_SetTerrainFlags(&game->map, x, y, MAP_TILEFLAG_WALKABLE);
        }
    }

    game->unit_count = 10;
    for (int i = 0; i < game->unit_count; ++i)
    {
        game->units[i] = (Unit){0};
    }

    for (int i = 0; i < 5; ++i)
    {
        int start_tx = 8 + i;
        int start_ty = 7 + (i % 5);
        Unit_Init(&game->units[i], &game->map, start_tx, start_ty);
        game->units[i].id = i;
        game->units[i].owner_id = 0;
        targets[i].target_tx = 42 - i;
        targets[i].target_ty = 11 - (i % 5);
        Command_MoveUnit(&game->units[i], &game->map, targets[i].target_tx, targets[i].target_ty, NULL, false);
    }

    for (int i = 0; i < 5; ++i)
    {
        int idx = 5 + i;
        int start_tx = 42 - i;
        int start_ty = 11 - (i % 5);
        Unit_Init(&game->units[idx], &game->map, start_tx, start_ty);
        game->units[idx].id = idx;
        game->units[idx].owner_id = 0;
        targets[idx].target_tx = 8 + i;
        targets[idx].target_ty = 7 + (i % 5);
        Command_MoveUnit(&game->units[idx], &game->map, targets[idx].target_tx, targets[idx].target_ty, NULL, false);
    }
}

static bool all_units_reached_targets(const GameState *game, const UnitTarget targets[10])
{
    for (int i = 0; i < 10; ++i)
    {
        const Unit *unit = &game->units[i];
        if (unit->tx != targets[i].target_tx || unit->ty != targets[i].target_ty)
        {
            return false;
        }
        if (unit->moving || unit->movement.current_index < unit->movement.count)
        {
            return false;
        }
    }

    return true;
}

static void run_corridor_scenario(uint64_t *out_checksum, int *out_completion_frame)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    Game_StartMatch(&game);

    UnitTarget targets[10] = {{0}};
    setup_corridor_crossing_scenario(&game, targets);

    uint64_t checksum = 17;
    int completion_frame = -1;
    for (int frame = 0; frame < 2200; ++frame)
    {
        Game_Update(&game, 1.0f / 30.0f);

        for (int i = 0; i < 10; ++i)
        {
            const Unit *unit = &game.units[i];
            checksum = checksum * 131 + (uint64_t)(unit->tx + 1);
            checksum = checksum * 131 + (uint64_t)(unit->ty + 1);
            checksum = checksum * 131 + (uint64_t)(unit->moving ? 1 : 0);
            checksum = checksum * 131 + (uint64_t)(unit->stuck_repath_attempts + 1);
        }

        if (completion_frame < 0 && all_units_reached_targets(&game, targets))
        {
            completion_frame = frame;
            break;
        }
    }

    *out_checksum = checksum;
    *out_completion_frame = completion_frame;
}

void Test_Phase49Signoff_Run(void)
{
    test_corridor_crossing_completes_with_bounded_progress();
    test_corridor_crossing_is_deterministic_across_runs();
}
