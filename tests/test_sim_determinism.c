#include <assert.h>
#include <stdint.h>
#include <string.h>

#include "../src/game/game.h"
#include "../src/core/command.h"
#include "../src/game/constants.h"

static uint64_t checksum_mix_u32(uint64_t current, uint32_t value)
{
    current ^= (uint64_t)value + 0x9e3779b97f4a7c15ull + (current << 6) + (current >> 2);
    return current;
}

static uint32_t float_bits(float value)
{
    uint32_t bits = 0;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static uint64_t checksum_game_state(const GameState *game)
{
    uint64_t checksum = 1469598103934665603ull;
    checksum = checksum_mix_u32(checksum, game->sim_tick);
    checksum = checksum_mix_u32(checksum, float_bits(game->time));
    checksum = checksum_mix_u32(checksum, (uint32_t)game->unit_count);
    checksum = checksum_mix_u32(checksum, (uint32_t)game->building_count);
    checksum = checksum_mix_u32(checksum, (uint32_t)game->resource_count);

    for (int i = 0; i < game->unit_count; ++i)
    {
        const Unit *u = &game->units[i];
        checksum = checksum_mix_u32(checksum, (uint32_t)u->id);
        checksum = checksum_mix_u32(checksum, (uint32_t)u->active);
        checksum = checksum_mix_u32(checksum, (uint32_t)(u->tx + 1024));
        checksum = checksum_mix_u32(checksum, (uint32_t)(u->ty + 1024));
        checksum = checksum_mix_u32(checksum, float_bits(u->wx));
        checksum = checksum_mix_u32(checksum, float_bits(u->wy));
        checksum = checksum_mix_u32(checksum, (uint32_t)(u->movement.count + 2048));
        checksum = checksum_mix_u32(checksum, (uint32_t)(u->movement.current_index + 2048));
        checksum = checksum_mix_u32(checksum, (uint32_t)u->task);
        checksum = checksum_mix_u32(checksum, (uint32_t)u->carry_amount);
        checksum = checksum_mix_u32(checksum, (uint32_t)u->health);
    }

    for (int i = 0; i < game->player_count; ++i)
    {
        const PlayerState *p = &game->players[i];
        checksum = checksum_mix_u32(checksum, (uint32_t)p->stockpile.food);
        checksum = checksum_mix_u32(checksum, (uint32_t)p->stockpile.wood);
        checksum = checksum_mix_u32(checksum, (uint32_t)p->stockpile.stone);
        checksum = checksum_mix_u32(checksum, (uint32_t)p->stockpile.gold);
        checksum = checksum_mix_u32(checksum, (uint32_t)p->population_used);
        checksum = checksum_mix_u32(checksum, (uint32_t)p->population_cap);
    }

    return checksum;
}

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
    assert(checksum_game_state(&a) == checksum_game_state(&b));
}

void Test_SimDeterminism_Run(void)
{
    test_fixed_step_is_stable_across_different_frame_chunking();
}
