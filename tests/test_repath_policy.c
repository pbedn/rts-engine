#include <assert.h>

#include "../src/game/game.h"

static void test_medium_stuck_stage_reissues_task_approach_path(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    Game_StartMatch(&game);

    for (int i = 0; i < game.unit_count; ++i)
    {
        if (game.units[i].owner_id != 0)
        {
            game.units[i].active = false;
        }
    }

    Unit *unit = &game.units[0];
    unit->tx = 5;
    unit->ty = 5;
    unit->wx = 5 * TILE_SIZE;
    unit->wy = 5 * TILE_SIZE;

    ResourceNode *resource = &game.resources[0];
    resource->active = true;
    resource->tx = 12;
    resource->ty = 5;
    resource->amount = 200;
    Map_SetOccupied(&game.map, resource->tx, resource->ty, true);

    unit->task = UNIT_TASK_TO_RESOURCE;
    unit->target_resource_id = 0;
    unit->movement.count = 1;
    unit->movement.current_index = 0;
    unit->movement.tiles[0][0] = unit->tx;
    unit->movement.tiles[0][1] = unit->ty;
    unit->moving = false;
    unit->last_progress_tx = unit->tx;
    unit->last_progress_ty = unit->ty;
    unit->stuck_seconds = 0.55f;
    unit->stuck_repath_attempts = 2;
    unit->stuck_repath_cooldown_seconds = 0.0f;

    Game_Update(&game, 1.0f / 30.0f);

    assert(unit->movement.count > 0 || unit->moving);
    if (unit->movement.count > 0)
    {
        int next_tx = unit->movement.tiles[unit->movement.current_index][0];
        int next_ty = unit->movement.tiles[unit->movement.current_index][1];
        assert(next_tx != unit->tx || next_ty != unit->ty);
    }
}

static void test_stuck_attempts_remain_bounded_under_persistent_stall(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    Game_StartMatch(&game);

    for (int i = 0; i < game.unit_count; ++i)
    {
        if (game.units[i].owner_id != 0)
        {
            game.units[i].active = false;
        }
    }

    Unit *unit = &game.units[0];
    unit->tx = 10;
    unit->ty = 10;
    unit->wx = 10 * TILE_SIZE;
    unit->wy = 10 * TILE_SIZE;

    // Surround with blockers so fallback step cannot move.
    Map_SetOccupied(&game.map, 11, 10, true);
    Map_SetOccupied(&game.map, 10, 11, true);
    Map_SetOccupied(&game.map, 9, 10, true);
    Map_SetOccupied(&game.map, 10, 9, true);

    ResourceNode *resource = &game.resources[0];
    resource->active = true;
    resource->tx = 15;
    resource->ty = 10;
    resource->amount = 200;
    Map_SetOccupied(&game.map, resource->tx, resource->ty, true);

    unit->task = UNIT_TASK_TO_RESOURCE;
    unit->target_resource_id = 0;
    unit->movement.count = 1;
    unit->movement.current_index = 0;
    unit->movement.tiles[0][0] = unit->tx;
    unit->movement.tiles[0][1] = unit->ty;
    unit->moving = false;
    unit->last_progress_tx = unit->tx;
    unit->last_progress_ty = unit->ty;
    unit->stuck_seconds = 0.55f;
    unit->stuck_repath_attempts = 5;
    unit->stuck_repath_cooldown_seconds = 0.0f;

    for (int step = 0; step < 300; ++step)
    {
        Game_Update(&game, 1.0f / 30.0f);
        assert(unit->stuck_repath_attempts <= 6);
        assert(unit->stuck_repath_cooldown_seconds >= 0.0f);
    }
}

void Test_RepathPolicy_Run(void)
{
    test_medium_stuck_stage_reissues_task_approach_path();
    test_stuck_attempts_remain_bounded_under_persistent_stall();
}
