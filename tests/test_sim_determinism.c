#include <assert.h>
#include <stdint.h>
#include <stddef.h>

#include "../src/game/game.h"
#include "../src/core/command.h"
#include "../src/game/constants.h"
#include "../src/core/sim_signature.h"

static void setup_identical_scenario(GameState *game)
{
    for (int i = 0; i < game->unit_count; ++i)
    {
        if (game->units[i].owner_id != 0)
        {
            game->units[i].active = false;
        }
        game->units[i].selected = false;
    }

    Unit *u0 = &game->units[0];
    Unit *u1 = &game->units[1];
    u0->tx = 8;  u0->ty = 8;  u0->wx = 8 * TILE_SIZE;  u0->wy = 8 * TILE_SIZE;
    u1->tx = 10; u1->ty = 8;  u1->wx = 10 * TILE_SIZE; u1->wy = 8 * TILE_SIZE;

    Command_MoveUnit(u0, &game->map, 30, 8, NULL, false);
    Command_MoveUnit(u1, &game->map, 28, 10, NULL, false);
}

static void advance_until_tick(GameState *game, uint32_t target_tick, const float *pattern, int pattern_count)
{
    int index = 0;
    while (game->sim_tick < target_tick)
    {
        Game_UpdateFrame(game, pattern[index]);
        index++;
        if (index >= pattern_count)
        {
            index = 0;
        }
    }
}

static void test_fixed_step_is_stable_across_different_frame_chunking(void)
{
    GameState a = (GameState){0};
    GameState b = (GameState){0};
    Game_Init(&a);
    Game_Init(&b);
    Game_StartMatch(&a);
    Game_StartMatch(&b);

    setup_identical_scenario(&a);
    setup_identical_scenario(&b);

    const uint32_t target_tick = a.sim_tick + 220;
    const float pattern_a[] = {1.0f / 60.0f};
    const float pattern_b[] = {1.0f / 120.0f, 1.0f / 75.0f, 1.0f / 90.0f, 1.0f / 80.0f};

    advance_until_tick(&a, target_tick, pattern_a, 1);
    advance_until_tick(&b, target_tick, pattern_b, 4);

    assert(a.sim_tick == b.sim_tick);
    assert(a.time == b.time);
    assert(SimSignature_FromGameState(&a) == SimSignature_FromGameState(&b));
}

void Test_SimDeterminism_Run(void)
{
    test_fixed_step_is_stable_across_different_frame_chunking();
}
