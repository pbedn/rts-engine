#include <assert.h>

#include "../src/game/game.h"

static void test_same_tile_claim_uses_deterministic_winner(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    Game_StartMatch(&game);

    for (int i = 0; i < game.unit_count; ++i)
    {
        game.units[i].active = false;
        game.units[i].moving = false;
        game.units[i].movement.count = 0;
        game.units[i].movement.current_index = 0;
    }

    Unit *u0 = &game.units[0];
    Unit *u1 = &game.units[1];
    u0->active = true;
    u1->active = true;
    u0->tx = 5; u0->ty = 5; u0->wx = 5 * TILE_SIZE; u0->wy = 5 * TILE_SIZE;
    u1->tx = 5; u1->ty = 6; u1->wx = 5 * TILE_SIZE; u1->wy = 6 * TILE_SIZE;
    u0->movement.tiles[0][0] = 6; u0->movement.tiles[0][1] = 5; u0->movement.count = 1; u0->movement.current_index = 0;
    u1->movement.tiles[0][0] = 6; u1->movement.tiles[0][1] = 5; u1->movement.count = 1; u1->movement.current_index = 0;
    u0->crowd_defer_ticks = 0;
    u1->crowd_defer_ticks = 0;

    Game_Update(&game, 1.0f / 60.0f);

    assert(u0->moving);
    assert(!u1->moving);
    assert(u1->crowd_defer_ticks == 0);
}

static void test_deferred_unit_advances_after_tile_is_freed(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    Game_StartMatch(&game);

    for (int i = 0; i < game.unit_count; ++i)
    {
        game.units[i].active = false;
        game.units[i].moving = false;
        game.units[i].movement.count = 0;
        game.units[i].movement.current_index = 0;
    }

    Unit *u0 = &game.units[0];
    Unit *u1 = &game.units[1];
    u0->active = true;
    u1->active = true;
    u0->tx = 5; u0->ty = 5; u0->wx = 5 * TILE_SIZE; u0->wy = 5 * TILE_SIZE;
    u1->tx = 5; u1->ty = 6; u1->wx = 5 * TILE_SIZE; u1->wy = 6 * TILE_SIZE;

    // Both units first compete for (6,5); winner then continues to (7,5).
    u0->movement.tiles[0][0] = 6; u0->movement.tiles[0][1] = 5;
    u0->movement.tiles[1][0] = 7; u0->movement.tiles[1][1] = 5;
    u0->movement.count = 2; u0->movement.current_index = 0;
    u1->movement.tiles[0][0] = 6; u1->movement.tiles[0][1] = 5;
    u1->movement.count = 1; u1->movement.current_index = 0;

    bool loser_progressed = false;
    for (int step = 0; step < 180; ++step)
    {
        Game_Update(&game, 1.0f / 30.0f);
        if (u1->tx != 5 || u1->ty != 6 || u1->moving)
        {
            loser_progressed = true;
            break;
        }
    }

    assert(loser_progressed);
}

void Test_CrowdFlow_Run(void)
{
    test_same_tile_claim_uses_deterministic_winner();
    test_deferred_unit_advances_after_tile_is_freed();
}
