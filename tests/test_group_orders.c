#include <assert.h>

#include "../src/game/game.h"

static void get_movement_last_tile(const Unit *unit, int *out_tx, int *out_ty)
{
    if (unit->movement.count <= 0)
    {
        *out_tx = unit->tx;
        *out_ty = unit->ty;
        return;
    }

    int last = unit->movement.count - 1;
    *out_tx = unit->movement.tiles[last][0];
    *out_ty = unit->movement.tiles[last][1];
}

static void test_group_move_assigns_shared_group_and_distinct_destinations(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    Game_StartMatch(&game);

    for (int i = 0; i < game.unit_count; ++i)
    {
        game.units[i].selected = false;
        if (game.units[i].owner_id != 0)
        {
            game.units[i].active = false;
        }
    }

    Unit *u0 = &game.units[0];
    Unit *u1 = &game.units[1];
    u0->selected = true;
    u1->selected = true;

    game.input.has_move_order = true;
    game.input.move_tx = 20;
    game.input.move_ty = 8;
    Game_Update(&game, 1.0f / 60.0f);

    assert(u0->order_group_id > 0);
    assert(u0->order_group_id == u1->order_group_id);
    assert(u0->group_leader_id == u1->group_leader_id);
    assert(u0->group_leader_id == u0->id);

    int u0_last_tx = -1;
    int u0_last_ty = -1;
    int u1_last_tx = -1;
    int u1_last_ty = -1;
    get_movement_last_tile(u0, &u0_last_tx, &u0_last_ty);
    get_movement_last_tile(u1, &u1_last_tx, &u1_last_ty);

    assert(u0_last_tx != u1_last_tx || u0_last_ty != u1_last_ty);
}

static void test_group_id_counter_wraps_to_positive_value(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    Game_StartMatch(&game);

    for (int i = 0; i < game.unit_count; ++i)
    {
        game.units[i].selected = false;
    }
    game.units[0].selected = true;
    game.next_order_group_id = 1000000001;

    game.input.has_move_order = true;
    game.input.move_tx = 12;
    game.input.move_ty = 8;
    Game_Update(&game, 1.0f / 60.0f);

    assert(game.units[0].order_group_id > 0);
    assert(game.next_order_group_id == 1);
}

void Test_GroupOrders_Run(void)
{
    test_group_move_assigns_shared_group_and_distinct_destinations();
    test_group_id_counter_wraps_to_positive_value();
}
