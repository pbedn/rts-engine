#include <assert.h>
#include <stddef.h>

#include "../src/game/game.h"
#include "../src/game/constants.h"
#include "../src/core/command.h"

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

static void test_run_ticks_matches_fixed_frame_progression(void)
{
    GameState by_frame = (GameState){0};
    GameState by_ticks = (GameState){0};
    Game_Init(&by_frame);
    Game_Init(&by_ticks);
    Game_StartMatch(&by_frame);
    Game_StartMatch(&by_ticks);

    Unit *f0 = &by_frame.units[0];
    Unit *t0 = &by_ticks.units[0];
    Command_MoveUnit(f0, &by_frame.map, 20, 8, NULL, false);
    Command_MoveUnit(t0, &by_ticks.map, 20, 8, NULL, false);

    for (int i = 0; i < 90; ++i)
    {
        Game_UpdateFrame(&by_frame, SIM_FIXED_DT_SECONDS);
    }
    Game_RunTicks(&by_ticks, 90);

    assert(by_frame.sim_tick == by_ticks.sim_tick);
    assert(by_frame.time == by_ticks.time);
    assert(by_frame.units[0].tx == by_ticks.units[0].tx);
    assert(by_frame.units[0].ty == by_ticks.units[0].ty);
    assert(by_frame.units[0].movement.current_index == by_ticks.units[0].movement.current_index);
    assert(by_frame.units[0].movement.count == by_ticks.units[0].movement.count);
}

void Test_FixedStep_Run(void)
{
    test_fixed_step_accumulator_emits_expected_tick_count();
    test_fixed_step_limits_catchup_steps_per_frame();
    test_run_ticks_matches_fixed_frame_progression();
}
