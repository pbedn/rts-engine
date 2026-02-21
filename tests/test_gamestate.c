#include <assert.h>
#include <stdbool.h>
#include <stddef.h>

#include "test_common.h"
#include "../src/core/building.h"
#include "../src/core/gamestate.h"
#include "../src/core/player.h"
#include "../src/core/resource.h"

static void test_gamestate_can_issue_move_and_build(void)
{
    GameState game = (GameState){0};
    make_empty_map(&game.map);

    assert(GameState_CanIssueMove(&game, 1, 1));
    assert(!GameState_CanIssueMove(&game, -1, 1));
    game.map.tiles[1][1].walkable = 0;
    assert(!GameState_CanIssueMove(&game, 1, 1));
    game.map.tiles[1][1].walkable = 1;
    game.map.tiles[1][1].occupied = 1;
    assert(!GameState_CanIssueMove(&game, 1, 1));

    make_empty_map(&game.map);
    assert(GameState_CanPlaceBuilding(&game, 0, 0, 2, 2));
    assert(!GameState_CanPlaceBuilding(&game, MAP_WIDTH - 1, MAP_HEIGHT - 1, 2, 2));
    assert(!GameState_CanPlaceBuilding(&game, 0, 0, 0, 2));
    assert(!GameState_CanPlaceBuilding(&game, 0, 0, 2, 0));
}

static void test_gamestate_resource_unit_and_building_lookup(void)
{
    GameState game = (GameState){0};

    game.resource_count = 3;
    game.resources[0] = (ResourceNode){.id = 0, .tx = 2, .ty = 3, .amount = 50, .type = RESOURCE_TYPE_WOOD, .active = true};
    game.resources[1] = (ResourceNode){.id = 1, .tx = 3, .ty = 3, .amount = 0, .type = RESOURCE_TYPE_GOLD, .active = false};
    game.resources[2] = (ResourceNode){.id = 2, .tx = 4, .ty = 3, .amount = 10, .type = RESOURCE_TYPE_STONE, .active = true};

    assert(GameState_FindResourceAt(&game, 2, 3) == 0);
    assert(GameState_FindResourceAt(&game, 3, 3) == -1);
    assert(GameState_FindResourceAt(&game, 4, 3) == 2);

    game.unit_count = 2;
    game.units[0] = (Unit){.id = 0, .tx = 5, .ty = 5, .active = true};
    game.units[1] = (Unit){.id = 1, .tx = 6, .ty = 5, .active = false};
    assert(GameState_FindUnitAt(&game, 5, 5) == 0);
    assert(GameState_FindUnitAt(&game, 6, 5) == -1);

    game.building_count = 2;
    game.buildings[0] = (Building){ .active = true, .owner_id = 0, .type = BUILDING_TYPE_HOUSE, .under_construction = true, .tx = 2, .ty = 2, .width = 2, .height = 2 };
    game.buildings[1] = (Building){ .active = true, .owner_id = 1, .type = BUILDING_TYPE_HOUSE, .under_construction = false, .tx = 6, .ty = 6, .width = 2, .height = 2 };
    assert(GameState_FindBuildingAt(&game, 2, 2, 0, true) == 0);
    assert(GameState_FindBuildingAt(&game, 3, 3, 0, false) == 0);
    assert(GameState_FindBuildingAt(&game, 4, 4, 0, false) == -1);  // exclusive max bounds
    assert(GameState_FindBuildingAt(&game, 2, 2, 1, false) == -1);
}

static void test_gamestate_afford_spend_and_refund_clamp(void)
{
    GameState game = (GameState){0};
    game.player_count = 1;
    Player_Init(&game.players[0], 0, STARTING_POP_CAP);
    game.players[0].stockpile = (ResourceStockpile){ .food = 10, .wood = 100, .stone = 20, .gold = 5 };

    ResourceStockpile cost = { .food = 2, .wood = 30, .stone = 5, .gold = 1 };
    assert(GameState_CanAfford(&game, 0, &cost));
    assert(!GameState_CanAfford(&game, 0, NULL));

    GameState_SpendResources(&game, 0, &cost);
    assert(game.players[0].stockpile.food == 8);
    assert(game.players[0].stockpile.wood == 70);

    GameState_RefundResources(&game, 0, &cost, 0.5f);
    assert(game.players[0].stockpile.food == 9);
    assert(game.players[0].stockpile.wood == 85);

    // ratio > 1.0 must clamp to full cost refund.
    GameState_RefundResources(&game, 0, &cost, 2.0f);
    assert(game.players[0].stockpile.food == 11);
    assert(game.players[0].stockpile.wood == 115);
}

static void test_player_population_spawn_and_defeat_state(void)
{
    GameState game = (GameState){0};
    game.player_count = 2;
    Player_Init(&game.players[0], 0, STARTING_POP_CAP);
    Player_Init(&game.players[1], 1, STARTING_POP_CAP);

    game.building_count = 1;
    game.buildings[0] = (Building){.active = true, .owner_id = 0, .pop_cap_bonus = BUILDING_POP_CAP_BONUS};

    game.unit_count = 2;
    game.units[0] = (Unit){.active = true, .owner_id = 0, .population_cost = 1};
    game.units[1] = (Unit){.active = true, .owner_id = 1, .population_cost = 1};

    GameState_RecalculatePlayers(&game);
    assert(game.players[0].population_cap == STARTING_POP_CAP + BUILDING_POP_CAP_BONUS);
    assert(game.players[0].population_used == 1);
    assert(GameState_CanSpawnUnitForPlayer(&game, 0, 1));
    assert(!GameState_CanSpawnUnitForPlayer(&game, 0, 0));

    game.units[1].active = false;
    game.buildings[0].active = false;
    GameState_UpdateDefeatStatus(&game);
    assert(game.players[1].defeated);
}

void Test_GameState_Run(void)
{
    test_gamestate_can_issue_move_and_build();
    test_gamestate_resource_unit_and_building_lookup();
    test_gamestate_afford_spend_and_refund_clamp();
    test_player_population_spawn_and_defeat_state();
}
