#include <assert.h>

#include "../src/game/game.h"
#include "../src/game/constants.h"

static void test_fixed_step_accumulator_emits_expected_tick_count(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    Game_StartMatch(&game);

    uint32_t base_tick = game.sim_tick;

    Game_UpdateFrame(&game, SIM_FIXED_DT_SECONDS * 0.5f);
    assert(game.sim_tick == base_tick);

    Game_UpdateFrame(&game, SIM_FIXED_DT_SECONDS * 0.6f);
    assert(game.sim_tick == base_tick + 1);
}

static void test_fixed_step_limits_catchup_steps_per_frame(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    Game_StartMatch(&game);

    uint32_t base_tick = game.sim_tick;
    Game_UpdateFrame(&game, 10.0f);

    int expected_steps = (int)(SIM_MAX_FRAME_SECONDS / SIM_FIXED_DT_SECONDS);
    if (expected_steps > SIM_MAX_STEPS_PER_FRAME)
    {
        expected_steps = SIM_MAX_STEPS_PER_FRAME;
    }
    assert(game.sim_tick == base_tick + (uint32_t)expected_steps);
}

void Test_FixedStep_Run(void)
{
    test_fixed_step_accumulator_emits_expected_tick_count();
    test_fixed_step_limits_catchup_steps_per_frame();
}
