/*
    test_all.c

    Current regression suite for core mechanics.
*/

#include <assert.h>
#include <stdbool.h>
#include <stdio.h>

#include "../src/core/command.h"
#include "../src/core/gamestate.h"
#include "../src/core/map.h"
#include "../src/core/pathfinding.h"
#include "../src/core/player.h"
#include "../src/core/resource.h"
#include "../src/core/unit.h"
#include "../src/game/game.h"

static void make_empty_map(Map *map)
{
    Map_Init(map);

    for (int y = 0; y < MAP_HEIGHT; ++y)
    {
        for (int x = 0; x < MAP_WIDTH; ++x)
        {
            map->tiles[y][x].walkable = 1;
            map->tiles[y][x].occupied = 0;
        }
    }
}

static bool is_tile_adjacent_to_rect(int unit_tx, int unit_ty, int tx, int ty, int width, int height)
{
    if (unit_tx >= tx && unit_tx < tx + width &&
        unit_ty >= ty && unit_ty < ty + height)
    {
        return false;
    }

    return unit_tx >= tx - 1 && unit_tx <= tx + width &&
           unit_ty >= ty - 1 && unit_ty <= ty + height;
}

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

static void test_pathfinding_straight_path(void)
{
    Map map;
    Path path = (Path){0};
    make_empty_map(&map);

    bool found = Pathfinding_FindPath(&map, 0, 0, 3, 0, &path);
    assert(found);
    assert(path.length == 4);
    assert(path.tiles[0][0] == 0 && path.tiles[0][1] == 0);
    assert(path.tiles[3][0] == 3 && path.tiles[3][1] == 0);
}

static void test_pathfinding_blocked_goal(void)
{
    Map map;
    Path path = (Path){0};
    make_empty_map(&map);

    map.tiles[0][3].walkable = 0;
    bool found = Pathfinding_FindPath(&map, 0, 0, 3, 0, &path);
    assert(!found);
}

static void test_pathfinding_same_tile(void)
{
    Map map;
    Path path = (Path){0};
    make_empty_map(&map);

    bool found = Pathfinding_FindPath(&map, 5, 5, 5, 5, &path);
    assert(found);
    assert(path.length == 1);
    assert(path.tiles[0][0] == 5 && path.tiles[0][1] == 5);
}

static void test_unit_init_defaults(void)
{
    Map map;
    Unit unit = (Unit){0};
    make_empty_map(&map);

    Unit_Init(&unit, &map, 2, 3);
    assert(unit.active);
    assert(unit.owner_id == 0);
    assert(unit.type == UNIT_TYPE_VILLAGER);
    assert(unit.tx == 2 && unit.ty == 3);
    assert(unit.health == UNIT_MAX_HEALTH);
    assert(unit.max_health == UNIT_MAX_HEALTH);
    assert(unit.attack_damage == UNIT_ATTACK_DAMAGE);
    assert(unit.carry_capacity == UNIT_CARRY_CAPACITY);
    assert(unit.carry_amount == 0);
    assert(unit.carry_resource_type == RESOURCE_TYPE_NONE);
    assert(unit.ai_state == UNIT_AI_NONE);
    assert(!Map_IsOccupied(&map, 2, 3));
}

static void test_unit_templates_and_apply(void)
{
    const UnitTemplate *villager = Unit_GetTemplate(UNIT_TYPE_VILLAGER);
    assert(villager != NULL);
    assert(villager->population_cost == 1);
    assert(villager->train_time_seconds > 0.0f);
    assert(villager->train_cost.food > 0);
    assert(Unit_TypeName(UNIT_TYPE_VILLAGER)[0] == 'V');

    Unit unit = (Unit){0};
    unit.health = 1;
    unit.max_health = 1;
    unit.attack_damage = 1;
    Unit_ApplyTemplate(&unit, UNIT_TYPE_VILLAGER);
    assert(unit.type == UNIT_TYPE_VILLAGER);
    assert(unit.max_health == villager->max_health);
    assert(unit.health == villager->max_health);
    assert(unit.attack_damage == villager->attack_damage);
}

static void test_unit_movement_does_not_touch_map_occupancy(void)
{
    Map map;
    Unit unit = (Unit){0};
    Path debug_path = (Path){0};
    make_empty_map(&map);

    Unit_Init(&unit, &map, 1, 1);
    assert(!Map_IsOccupied(&map, 1, 1));

    Command_MoveUnit(&unit, &map, 4, 1, &debug_path);
    for (int i = 0; i < 300; ++i)
    {
        Unit_Update(&unit, &map, 1.0f / 60.0f);
    }

    // Units are now continuous movers and should not reserve tile occupancy.
    assert(!Map_IsOccupied(&map, unit.tx, unit.ty));
}

static void test_command_move_unit_queue_population(void)
{
    Map map;
    Unit unit = (Unit){0};
    Path debug_path = (Path){0};
    make_empty_map(&map);
    Unit_Init(&unit, &map, 0, 0);

    Command_MoveUnit(&unit, &map, 3, 0, &debug_path);
    assert(unit.movement.count == 3);
    assert(unit.movement.current_index == 0);
    assert(unit.movement.tiles[0][0] == 1 && unit.movement.tiles[0][1] == 0);
    assert(unit.movement.tiles[2][0] == 3 && unit.movement.tiles[2][1] == 0);
    assert(debug_path.length == 4);
}

static void test_command_move_unit_failed_path_clears_queue(void)
{
    Map map;
    Unit unit = (Unit){0};
    Path debug_path = (Path){0};
    make_empty_map(&map);
    Unit_Init(&unit, &map, 0, 0);

    Command_MoveUnit(&unit, &map, 3, 0, &debug_path);
    assert(unit.movement.count > 0);

    map.tiles[0][3].walkable = 0;
    Command_MoveUnit(&unit, &map, 3, 0, &debug_path);
    assert(unit.movement.count == 0);
    assert(unit.movement.current_index == 0);
}

static void test_resource_init_and_names(void)
{
    ResourceNode r = (ResourceNode){0};

    Resource_Init(&r, 7, 4, 6, 99, RESOURCE_TYPE_GOLD);
    assert(r.id == 7);
    assert(r.tx == 4 && r.ty == 6);
    assert(r.amount == 99);
    assert(r.type == RESOURCE_TYPE_GOLD);
    assert(r.active);
    assert(Resource_TypeShortName(RESOURCE_TYPE_FOOD)[0] == 'F');
    assert(Resource_TypeShortName(RESOURCE_TYPE_WOOD)[0] == 'W');
    assert(Resource_TypeShortName(RESOURCE_TYPE_STONE)[0] == 'S');
    assert(Resource_TypeShortName(RESOURCE_TYPE_GOLD)[0] == 'G');
}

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
    game.map.tiles[0][0].occupied = 1;
    assert(!GameState_CanPlaceBuilding(&game, 0, 0, 2, 2));
}

static void test_gamestate_resource_and_unit_lookup(void)
{
    GameState game = (GameState){0};

    game.resource_count = 3;
    game.resources[0] = (ResourceNode){.id = 0, .tx = 2, .ty = 3, .amount = 50, .type = RESOURCE_TYPE_WOOD, .active = true};
    game.resources[1] = (ResourceNode){.id = 1, .tx = 3, .ty = 3, .amount = 0, .type = RESOURCE_TYPE_GOLD, .active = false};
    game.resources[2] = (ResourceNode){.id = 2, .tx = 4, .ty = 3, .amount = 10, .type = RESOURCE_TYPE_STONE, .active = true};

    assert(GameState_FindResourceAt(&game, 2, 3) == 0);
    assert(GameState_FindResourceAt(&game, 3, 3) == -1);
    assert(GameState_FindResourceAt(&game, 4, 3) == 2);

    game.unit_count = 3;
    game.units[0] = (Unit){.id = 0, .tx = 5, .ty = 5, .active = true};
    game.units[1] = (Unit){.id = 1, .tx = 6, .ty = 5, .active = false};
    game.units[2] = (Unit){.id = 2, .tx = 7, .ty = 5, .active = true};

    assert(GameState_FindUnitAt(&game, 5, 5) == 0);
    assert(GameState_FindUnitAt(&game, 6, 5) == -1);
    assert(GameState_FindUnitAt(&game, 7, 5) == 2);
}

static void test_player_init_defaults(void)
{
    PlayerState player = (PlayerState){0};
    Player_Init(&player, 3, STARTING_POP_CAP);

    assert(player.id == 3);
    assert(player.active);
    assert(!player.defeated);
    assert(player.population_used == 0);
    assert(player.population_cap == STARTING_POP_CAP);
    assert(player.stockpile.food == 0);
    assert(player.stockpile.wood == 0);
    assert(player.stockpile.stone == 0);
    assert(player.stockpile.gold == 0);
}

static void test_gamestate_population_recalc_and_spawn_check(void)
{
    GameState game = (GameState){0};
    game.player_count = 2;
    Player_Init(&game.players[0], 0, STARTING_POP_CAP);
    Player_Init(&game.players[1], 1, STARTING_POP_CAP);

    game.building_count = 2;
    game.buildings[0] = (Building){.active = true, .owner_id = 0, .pop_cap_bonus = BUILDING_POP_CAP_BONUS};
    game.buildings[1] = (Building){.active = true, .owner_id = 1, .pop_cap_bonus = BUILDING_POP_CAP_BONUS};

    game.unit_count = 3;
    game.units[0] = (Unit){.active = true, .owner_id = 0, .population_cost = 1};
    game.units[1] = (Unit){.active = true, .owner_id = 0, .population_cost = 1};
    game.units[2] = (Unit){.active = true, .owner_id = 1, .population_cost = 1};

    GameState_RecalculatePlayers(&game);

    assert(game.players[0].population_cap == STARTING_POP_CAP + BUILDING_POP_CAP_BONUS);
    assert(game.players[1].population_cap == STARTING_POP_CAP + BUILDING_POP_CAP_BONUS);
    assert(game.players[0].population_used == 2);
    assert(game.players[1].population_used == 1);

    assert(GameState_CanSpawnUnitForPlayer(&game, 0, 1));
    game.players[0].population_used = game.players[0].population_cap;
    assert(!GameState_CanSpawnUnitForPlayer(&game, 0, 1));
    assert(!GameState_CanSpawnUnitForPlayer(&game, 0, 0));
    assert(!GameState_CanSpawnUnitForPlayer(&game, 5, 1));
}

static void test_gamestate_defeat_status(void)
{
    GameState game = (GameState){0};
    game.player_count = 2;
    Player_Init(&game.players[0], 0, STARTING_POP_CAP);
    Player_Init(&game.players[1], 1, STARTING_POP_CAP);

    game.unit_count = 2;
    game.units[0] = (Unit){.active = true, .owner_id = 0, .population_cost = 1};
    game.units[1] = (Unit){.active = false, .owner_id = 1, .population_cost = 1};

    game.building_count = 1;
    game.buildings[0] = (Building){.active = true, .owner_id = 1, .pop_cap_bonus = BUILDING_POP_CAP_BONUS};

    GameState_UpdateDefeatStatus(&game);
    assert(!game.players[0].defeated);
    assert(!game.players[1].defeated);

    game.buildings[0].active = false;
    GameState_UpdateDefeatStatus(&game);
    assert(game.players[1].defeated);
}

static void test_command_feedback_lifecycle(void)
{
    GameState game = (GameState){0};

    GameState_PushCommandFeedback(&game, COMMAND_FEEDBACK_MOVE, 5, 6, -1, 0.5f);
    assert(game.command_feedback.active);
    assert(game.command_feedback.type == COMMAND_FEEDBACK_MOVE);
    assert(game.command_feedback.tx == 5);
    assert(game.command_feedback.ty == 6);
    assert(game.command_feedback.target_unit_id == -1);

    GameState_UpdateCommandFeedback(&game, 0.2f);
    assert(game.command_feedback.active);
    assert(game.command_feedback.ttl_seconds > 0.0f);

    GameState_UpdateCommandFeedback(&game, 0.4f);
    assert(!game.command_feedback.active);
    assert(game.command_feedback.type == COMMAND_FEEDBACK_NONE);
}

static void test_building_blueprint_and_init_fields(void)
{
    const BuildingBlueprint *house = Building_GetBlueprint(BUILDING_TYPE_HOUSE);
    assert(house != NULL);
    assert(house->width > 0 && house->height > 0);
    assert(house->build_time_seconds > 0.0f);
    assert(house->cost.wood > 0);

    Building b = (Building){0};
    Building_Init(
        &b,
        4,
        0,
        3,
        2,
        house->width,
        house->height,
        house->pop_cap_bonus,
        house->type,
        true,
        house->build_time_seconds,
        1
    );
    assert(b.active);
    assert(b.owner_id == 0);
    assert(b.type == BUILDING_TYPE_HOUSE);
    assert(b.under_construction);
    assert(b.build_time_seconds == house->build_time_seconds);
    assert(b.build_progress_seconds == 0.0f);
    assert(b.builder_unit_id == 1);
    assert(!b.has_rally_point);
    assert(b.training_queue_count == 0);
    assert(b.training_progress_seconds == 0.0f);
}

static void test_gamestate_afford_spend_refund_and_prereq(void)
{
    GameState game = (GameState){0};
    game.player_count = 1;
    Player_Init(&game.players[0], 0, STARTING_POP_CAP);
    game.players[0].stockpile = (ResourceStockpile){ .food = 10, .wood = 100, .stone = 20, .gold = 5 };

    const BuildingBlueprint *house = Building_GetBlueprint(BUILDING_TYPE_HOUSE);
    assert(house != NULL);
    assert(GameState_CanAfford(&game, 0, &house->cost));

    GameState_SpendResources(&game, 0, &house->cost);
    assert(game.players[0].stockpile.wood == 100 - house->cost.wood);
    GameState_RefundResources(&game, 0, &house->cost, 0.5f);
    assert(game.players[0].stockpile.wood == 100 - house->cost.wood + (int)(house->cost.wood * 0.5f));

    game.building_count = 1;
    game.buildings[0] = (Building){ .active = true, .owner_id = 0, .type = BUILDING_TYPE_TOWN_CENTER, .under_construction = false };
    assert(GameState_HasBuildingType(&game, 0, BUILDING_TYPE_TOWN_CENTER, true));
    assert(!GameState_HasBuildingType(&game, 0, BUILDING_TYPE_STORAGE_PIT, true));

    game.building_count = 2;
    game.buildings[0] = (Building){ .active = true, .owner_id = 0, .type = BUILDING_TYPE_HOUSE, .under_construction = true, .tx = 2, .ty = 2, .width = 2, .height = 2 };
    game.buildings[1] = (Building){ .active = true, .owner_id = 1, .type = BUILDING_TYPE_HOUSE, .under_construction = false, .tx = 6, .ty = 6, .width = 2, .height = 2 };
    assert(GameState_FindBuildingAt(&game, 2, 2, 0, true) == 0);
    assert(GameState_FindBuildingAt(&game, 2, 2, 0, false) == 0);
    assert(GameState_FindBuildingAt(&game, 2, 2, 1, false) == -1);
    assert(GameState_FindBuildingAt(&game, 6, 6, 1, true) == -1);
}

static void test_build_assist_reassigns_builder_immediately(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);

    for (int i = 0; i < game.unit_count; ++i)
    {
        game.units[i].selected = false;
    }
    game.units[0].selected = true;

    game.input.has_build_request = true;
    game.input.build_tx = 6;
    game.input.build_ty = 5;
    game.input.build_type = BUILDING_TYPE_HOUSE;
    Game_Update(&game, 1.0f / 60.0f);

    assert(game.building_count == 2);
    assert(game.buildings[1].builder_unit_id == 0);
    assert(game.units[0].target_building_id == 1);

    game.input.has_build_request = true;
    game.input.build_tx = 12;
    game.input.build_ty = 5;
    game.input.build_type = BUILDING_TYPE_HOUSE;
    Game_Update(&game, 1.0f / 60.0f);

    assert(game.building_count == 3);
    assert(game.buildings[2].builder_unit_id == 0);
    assert(game.buildings[1].builder_unit_id == -1);
    assert(game.units[0].target_building_id == 2);

    int before_assist_last_tx = -1;
    int before_assist_last_ty = -1;
    get_movement_last_tile(&game.units[0], &before_assist_last_tx, &before_assist_last_ty);
    assert(is_tile_adjacent_to_rect(
        before_assist_last_tx,
        before_assist_last_ty,
        game.buildings[2].tx,
        game.buildings[2].ty,
        game.buildings[2].width,
        game.buildings[2].height
    ));

    game.input.has_build_assist_request = true;
    game.input.assist_building_id = 1;
    Game_Update(&game, 1.0f / 60.0f);

    assert(game.buildings[1].builder_unit_id == 0);
    assert(game.buildings[2].builder_unit_id == -1);
    assert(game.units[0].target_building_id == 1);

    int after_assist_last_tx = -1;
    int after_assist_last_ty = -1;
    get_movement_last_tile(&game.units[0], &after_assist_last_tx, &after_assist_last_ty);
    assert(is_tile_adjacent_to_rect(
        after_assist_last_tx,
        after_assist_last_ty,
        game.buildings[1].tx,
        game.buildings[1].ty,
        game.buildings[1].width,
        game.buildings[1].height
    ));
}

static void test_enemy_units_are_weaker_for_testing(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);

    bool found_enemy = false;
    for (int i = 0; i < game.unit_count; ++i)
    {
        const Unit *unit = &game.units[i];
        if (!unit->active || unit->owner_id != 1)
        {
            continue;
        }

        found_enemy = true;
        assert(unit->max_health < UNIT_MAX_HEALTH);
        assert(unit->health == unit->max_health);
        assert(unit->attack_damage < UNIT_ATTACK_DAMAGE);
    }

    assert(found_enemy);
}

static void test_training_queue_deterministic_multi_spawn(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);

    const UnitTemplate *villager = Unit_GetTemplate(UNIT_TYPE_VILLAGER);
    assert(villager != NULL);

    Building *town_center = &game.buildings[0];
    assert(town_center->active);
    assert(town_center->type == BUILDING_TYPE_TOWN_CENTER);
    assert(!town_center->under_construction);

    game.players[0].stockpile.food = 1000;

    game.input.has_train_request = true;
    game.input.train_building_id = town_center->id;
    Game_Update(&game, 1.0f / 60.0f);
    game.input.has_train_request = true;
    game.input.train_building_id = town_center->id;
    Game_Update(&game, 1.0f / 60.0f);

    int before_units = game.unit_count;
    assert(town_center->training_queue_count == 2);

    float dt = villager->train_time_seconds * 2.0f + 0.25f;
    Game_Update(&game, dt);

    assert(game.unit_count == before_units + 2);
    assert(town_center->training_queue_count == 0);
    assert(town_center->training_progress_seconds == 0.0f);
}

int main(void)
{
    printf("Running core test suite...\n");

    test_pathfinding_straight_path();
    test_pathfinding_blocked_goal();
    test_pathfinding_same_tile();
    test_unit_init_defaults();
    test_unit_templates_and_apply();
    test_unit_movement_does_not_touch_map_occupancy();
    test_command_move_unit_queue_population();
    test_command_move_unit_failed_path_clears_queue();
    test_resource_init_and_names();
    test_gamestate_can_issue_move_and_build();
    test_gamestate_resource_and_unit_lookup();
    test_player_init_defaults();
    test_gamestate_population_recalc_and_spawn_check();
    test_gamestate_defeat_status();
    test_command_feedback_lifecycle();
    test_building_blueprint_and_init_fields();
    test_gamestate_afford_spend_refund_and_prereq();
    test_build_assist_reassigns_builder_immediately();
    test_enemy_units_are_weaker_for_testing();
    test_training_queue_deterministic_multi_spawn();

    printf("All core tests passed.\n");
    return 0;
}
