#include <assert.h>
#include <stddef.h>
#include <string.h>

#include "../src/game/game.h"
#include "../src/core/unit.h"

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

static void test_build_assist_reassigns_builder_immediately(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    Game_StartMatch(&game);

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

static void test_enemy_units_use_default_combat_stats(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    Game_StartMatch(&game);

    bool found_enemy = false;
    for (int i = 0; i < game.unit_count; ++i)
    {
        const Unit *unit = &game.units[i];
        if (!unit->active || unit->owner_id != 1)
        {
            continue;
        }

        found_enemy = true;
        assert(unit->max_health == UNIT_MAX_HEALTH);
        assert(unit->health == unit->max_health);
        assert(unit->attack_damage == UNIT_ATTACK_DAMAGE);
    }

    assert(found_enemy);
}

static void test_training_queue_deterministic_multi_spawn(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    Game_StartMatch(&game);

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

static void test_age_up_request_spends_resources_and_completes(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    Game_StartMatch(&game);

    Building *town_center = &game.buildings[0];
    assert(town_center->active);
    assert(town_center->type == BUILDING_TYPE_TOWN_CENTER);

    game.selected_building_id = town_center->id;
    game.players[0].stockpile.food = 1000;
    game.players[0].stockpile.wood = 1000;

    // Age 2 requires at least one completed house.
    Building *house = &game.buildings[game.building_count];
    Building_Init(
        house,
        game.building_count,
        0,
        3,
        3,
        BUILDING_FOOTPRINT_W,
        BUILDING_FOOTPRINT_H,
        BUILDING_POP_CAP_BONUS,
        BUILDING_TYPE_HOUSE,
        false,
        0.0f,
        -1
    );
    game.building_count++;

    int food_before = game.players[0].stockpile.food;
    int wood_before = game.players[0].stockpile.wood;
    int age_before = (int)game.players[0].age;

    game.input.has_age_up_request = true;
    game.input.age_up_player_id = 0;
    Game_Update(&game, 1.0f / 60.0f);

    assert(game.players[0].age_up_in_progress);
    assert(game.players[0].stockpile.food == food_before - AGE2_UP_FOOD_COST);
    assert(game.players[0].stockpile.wood == wood_before - AGE2_UP_WOOD_COST);

    for (int i = 0; i < 2000 && game.players[0].age_up_in_progress; ++i)
    {
        Game_Update(&game, 1.0f / 30.0f);
    }

    assert(!game.players[0].age_up_in_progress);
    assert((int)game.players[0].age == age_before + 1);
}

static void test_age_up_requires_prerequisite_buildings(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    Game_StartMatch(&game);

    // Age 1->2 needs a completed house; initial state should reject age-up.
    game.players[0].stockpile.food = 1000;
    game.players[0].stockpile.wood = 1000;
    int food_before = game.players[0].stockpile.food;
    int wood_before = game.players[0].stockpile.wood;

    game.input.has_age_up_request = true;
    game.input.age_up_player_id = 0;
    Game_Update(&game, 1.0f / 60.0f);

    assert(!game.players[0].age_up_in_progress);
    assert(game.players[0].stockpile.food == food_before);
    assert(game.players[0].stockpile.wood == wood_before);
}

static void test_logistics_research_spends_and_applies_bonus(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    Game_StartMatch(&game);

    // Satisfy age-up prerequisite for Age 2.
    Building *house = &game.buildings[game.building_count];
    Building_Init(
        house,
        game.building_count,
        0,
        3,
        3,
        BUILDING_FOOTPRINT_W,
        BUILDING_FOOTPRINT_H,
        BUILDING_POP_CAP_BONUS,
        BUILDING_TYPE_HOUSE,
        false,
        0.0f,
        -1
    );
    game.building_count++;

    game.players[0].stockpile.food = 2000;
    game.players[0].stockpile.wood = 2000;

    // Reach Age 2.
    game.input.has_age_up_request = true;
    game.input.age_up_player_id = 0;
    Game_Update(&game, 1.0f / 60.0f);
    for (int i = 0; i < 2000 && game.players[0].age_up_in_progress; ++i)
    {
        Game_Update(&game, 1.0f / 30.0f);
    }
    assert(game.players[0].age >= PLAYER_AGE_2);

    int food_before = game.players[0].stockpile.food;
    int wood_before = game.players[0].stockpile.wood;
    int bonus_before = game.players[0].population_cap_bonus_tech;

    game.input.has_research_request = true;
    game.input.research_player_id = 0;
    game.input.research_type = TECHNOLOGY_LOGISTICS;
    Game_Update(&game, 1.0f / 60.0f);

    assert(game.players[0].research_in_progress);
    assert(game.players[0].stockpile.food == food_before - RESEARCH_LOGISTICS_FOOD_COST);
    assert(game.players[0].stockpile.wood == wood_before - RESEARCH_LOGISTICS_WOOD_COST);

    for (int i = 0; i < 2000 && game.players[0].research_in_progress; ++i)
    {
        Game_Update(&game, 1.0f / 30.0f);
    }

    assert(game.players[0].researched[TECHNOLOGY_LOGISTICS]);
    assert(game.players[0].population_cap_bonus_tech == bonus_before + RESEARCH_LOGISTICS_POP_CAP_BONUS);
}

static void test_hand_cart_requires_logistics_and_increases_gather_bonus(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    Game_StartMatch(&game);

    // Satisfy age-up prerequisites: house for age 2, storage pit for age 3.
    Building *house = &game.buildings[game.building_count];
    Building_Init(
        house,
        game.building_count,
        0,
        3,
        3,
        BUILDING_FOOTPRINT_W,
        BUILDING_FOOTPRINT_H,
        BUILDING_POP_CAP_BONUS,
        BUILDING_TYPE_HOUSE,
        false,
        0.0f,
        -1
    );
    game.building_count++;

    Building *storage = &game.buildings[game.building_count];
    Building_Init(
        storage,
        game.building_count,
        0,
        6,
        3,
        BUILDING_FOOTPRINT_W,
        BUILDING_FOOTPRINT_H,
        0,
        BUILDING_TYPE_STORAGE_PIT,
        false,
        0.0f,
        -1
    );
    game.building_count++;

    game.players[0].stockpile.food = 3000;
    game.players[0].stockpile.wood = 3000;
    game.players[0].stockpile.stone = 1000;

    // Hand cart should fail before logistics.
    game.input.has_research_request = true;
    game.input.research_player_id = 0;
    game.input.research_type = TECHNOLOGY_HAND_CART;
    Game_Update(&game, 1.0f / 60.0f);
    assert(!game.players[0].research_in_progress);

    // Age up to 3.
    game.input.has_age_up_request = true;
    game.input.age_up_player_id = 0;
    Game_Update(&game, 1.0f / 60.0f);
    for (int i = 0; i < 3000 && game.players[0].age_up_in_progress; ++i)
    {
        Game_Update(&game, 1.0f / 30.0f);
    }
    game.input.has_age_up_request = true;
    game.input.age_up_player_id = 0;
    Game_Update(&game, 1.0f / 60.0f);
    for (int i = 0; i < 3000 && game.players[0].age_up_in_progress; ++i)
    {
        Game_Update(&game, 1.0f / 30.0f);
    }
    assert(game.players[0].age >= PLAYER_AGE_3);

    // Research logistics first.
    game.input.has_research_request = true;
    game.input.research_player_id = 0;
    game.input.research_type = TECHNOLOGY_LOGISTICS;
    Game_Update(&game, 1.0f / 60.0f);
    for (int i = 0; i < 3000 && game.players[0].research_in_progress; ++i)
    {
        Game_Update(&game, 1.0f / 30.0f);
    }
    assert(game.players[0].researched[TECHNOLOGY_LOGISTICS]);

    int wood_bonus_before = game.players[0].gather_bonus_per_cycle[RESOURCE_TYPE_WOOD];

    game.input.has_research_request = true;
    game.input.research_player_id = 0;
    game.input.research_type = TECHNOLOGY_HAND_CART;
    Game_Update(&game, 1.0f / 60.0f);
    assert(game.players[0].research_in_progress);
    for (int i = 0; i < 3000 && game.players[0].research_in_progress; ++i)
    {
        Game_Update(&game, 1.0f / 30.0f);
    }

    assert(game.players[0].researched[TECHNOLOGY_HAND_CART]);
    assert(game.players[0].gather_bonus_per_cycle[RESOURCE_TYPE_WOOD] == wood_bonus_before + RESEARCH_HAND_CART_GATHER_BONUS);
}

static void test_storage_pit_build_is_age_gated(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    Game_StartMatch(&game);

    for (int i = 0; i < game.unit_count; ++i)
    {
        game.units[i].selected = false;
    }
    game.units[0].selected = true;

    game.players[0].stockpile.wood = 2000;
    int before_buildings = game.building_count;

    // Age 1: storage pit must be rejected.
    game.input.has_build_request = true;
    game.input.build_tx = 12;
    game.input.build_ty = 7;
    game.input.build_type = BUILDING_TYPE_STORAGE_PIT;
    game.input.build_queue_append = false;
    Game_Update(&game, 1.0f / 60.0f);
    assert(game.building_count == before_buildings);

    // Add completed house to satisfy age-up prerequisite.
    Building *house = &game.buildings[game.building_count];
    Building_Init(
        house,
        game.building_count,
        0,
        3,
        3,
        BUILDING_FOOTPRINT_W,
        BUILDING_FOOTPRINT_H,
        BUILDING_POP_CAP_BONUS,
        BUILDING_TYPE_HOUSE,
        false,
        0.0f,
        -1
    );
    game.building_count++;

    game.input.has_age_up_request = true;
    game.input.age_up_player_id = 0;
    Game_Update(&game, 1.0f / 60.0f);
    for (int i = 0; i < 3000 && game.players[0].age_up_in_progress; ++i)
    {
        Game_Update(&game, 1.0f / 30.0f);
    }
    assert(game.players[0].age >= PLAYER_AGE_2);

    game.input.has_build_request = true;
    game.input.build_tx = 12;
    game.input.build_ty = 7;
    game.input.build_type = BUILDING_TYPE_STORAGE_PIT;
    game.input.build_queue_append = false;
    Game_Update(&game, 1.0f / 60.0f);
    assert(game.building_count == before_buildings + 2);
}

static void test_pack_frames_increases_carry_capacity_for_existing_and_new_units(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    Game_StartMatch(&game);

    // Satisfy prerequisites for Age 3.
    Building *house = &game.buildings[game.building_count];
    Building_Init(
        house,
        game.building_count,
        0,
        3,
        3,
        BUILDING_FOOTPRINT_W,
        BUILDING_FOOTPRINT_H,
        BUILDING_POP_CAP_BONUS,
        BUILDING_TYPE_HOUSE,
        false,
        0.0f,
        -1
    );
    game.building_count++;

    Building *storage = &game.buildings[game.building_count];
    Building_Init(
        storage,
        game.building_count,
        0,
        6,
        3,
        BUILDING_FOOTPRINT_W,
        BUILDING_FOOTPRINT_H,
        0,
        BUILDING_TYPE_STORAGE_PIT,
        false,
        0.0f,
        -1
    );
    game.building_count++;

    game.players[0].stockpile.food = 5000;
    game.players[0].stockpile.wood = 5000;
    game.players[0].stockpile.stone = 5000;

    // Reach Age 3.
    game.input.has_age_up_request = true;
    game.input.age_up_player_id = 0;
    Game_Update(&game, 1.0f / 60.0f);
    for (int i = 0; i < 3000 && game.players[0].age_up_in_progress; ++i)
    {
        Game_Update(&game, 1.0f / 30.0f);
    }
    game.input.has_age_up_request = true;
    game.input.age_up_player_id = 0;
    Game_Update(&game, 1.0f / 60.0f);
    for (int i = 0; i < 3000 && game.players[0].age_up_in_progress; ++i)
    {
        Game_Update(&game, 1.0f / 30.0f);
    }
    assert(game.players[0].age >= PLAYER_AGE_3);

    // Research chain: logistics -> hand cart -> pack frames.
    game.input.has_research_request = true;
    game.input.research_player_id = 0;
    game.input.research_type = TECHNOLOGY_LOGISTICS;
    Game_Update(&game, 1.0f / 60.0f);
    for (int i = 0; i < 3000 && game.players[0].research_in_progress; ++i)
    {
        Game_Update(&game, 1.0f / 30.0f);
    }

    game.input.has_research_request = true;
    game.input.research_player_id = 0;
    game.input.research_type = TECHNOLOGY_HAND_CART;
    Game_Update(&game, 1.0f / 60.0f);
    for (int i = 0; i < 3000 && game.players[0].research_in_progress; ++i)
    {
        Game_Update(&game, 1.0f / 30.0f);
    }

    int existing_carry_before = game.units[0].carry_capacity;
    game.input.has_research_request = true;
    game.input.research_player_id = 0;
    game.input.research_type = TECHNOLOGY_PACK_FRAMES;
    Game_Update(&game, 1.0f / 60.0f);
    for (int i = 0; i < 3000 && game.players[0].research_in_progress; ++i)
    {
        Game_Update(&game, 1.0f / 30.0f);
    }

    assert(game.players[0].researched[TECHNOLOGY_PACK_FRAMES]);
    assert(game.units[0].carry_capacity == existing_carry_before + RESEARCH_PACK_FRAMES_CARRY_BONUS);

    // New trained villager should inherit upgraded carry capacity.
    Building *tc = &game.buildings[0];
    int before_units = game.unit_count;
    game.input.has_train_request = true;
    game.input.train_building_id = tc->id;
    Game_Update(&game, 1.0f / 60.0f);

    const UnitTemplate *villager = Unit_GetTemplate(UNIT_TYPE_VILLAGER);
    assert(villager != NULL);
    for (int i = 0; i < 2000 && game.unit_count == before_units; ++i)
    {
        Game_Update(&game, 1.0f / 30.0f);
    }
    assert(game.unit_count == before_units + 1);
    assert(game.units[before_units].carry_capacity ==
           game.economy.unit_carry_capacity + game.players[0].carry_capacity_bonus_tech);
}

static void test_town_center_rally_on_resource_starts_gathering_after_spawn(void)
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

    Building *town_center = &game.buildings[0];
    assert(town_center->active);
    assert(town_center->type == BUILDING_TYPE_TOWN_CENTER);

    int resource_id = 0;
    assert(game.resources[resource_id].active);
    town_center->has_rally_point = true;
    town_center->rally_tx = game.resources[resource_id].tx;
    town_center->rally_ty = game.resources[resource_id].ty;

    game.players[0].stockpile.food = 1000;
    int before_units = game.unit_count;

    game.input.has_train_request = true;
    game.input.train_building_id = town_center->id;
    Game_Update(&game, 1.0f / 60.0f);

    const UnitTemplate *villager = Unit_GetTemplate(UNIT_TYPE_VILLAGER);
    assert(villager != NULL);
    Game_Update(&game, villager->train_time_seconds + 0.1f);

    assert(game.unit_count == before_units + 1);
    Unit *spawned = &game.units[before_units];
    assert(spawned->owner_id == 0);
    assert(spawned->target_resource_id == resource_id);
    assert(spawned->task == UNIT_TASK_TO_RESOURCE || spawned->task == UNIT_TASK_GATHERING);

    bool gathered_anything = false;
    for (int step = 0; step < 900; ++step)
    {
        Game_Update(&game, 1.0f / 30.0f);
        if (spawned->carry_amount > 0 || spawned->task == UNIT_TASK_TO_DROPOFF)
        {
            gathered_anything = true;
            break;
        }
    }
    assert(gathered_anything);
}

static void test_scene_toggle_roundtrip(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);

    assert(game.active_scene == SCENE_MENU);
    Game_StartMatch(&game);
    assert(game.active_scene == SCENE_MATCH);
    Game_ToggleScene(&game);
    assert(game.active_scene == SCENE_TECH);
    Game_ToggleScene(&game);
    assert(game.active_scene == SCENE_MATCH);
}

static void test_editor_scene_entry_and_return_to_menu(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    assert(game.active_scene == SCENE_MENU);
    assert(game.editor.map_name_box.text[0] != '\0');
    assert(!game.editor.map_name_box.active);

    Game_OpenEditor(&game);
    assert(game.active_scene == SCENE_EDITOR);

    Game_OpenMenu(&game);
    assert(game.active_scene == SCENE_MENU);
}

static void test_start_match_with_map_stem_loads_requested_map(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);

    assert(Game_StartMatchWithMapStem(&game, "default_v1"));
    assert(game.active_scene == SCENE_MATCH);
    assert(game.menu_selected_map_stem[0] != '\0');
    assert(strcmp(game.menu_selected_map_stem, "default_v1") == 0);
}

static void test_start_match_with_map_stem_rejects_missing_map(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);

    assert(!Game_StartMatchWithMapStem(&game, "map_that_does_not_exist"));
}

static void test_game_init_uses_map_authored_spawns(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    Game_StartMatch(&game);

    assert(game.map.player_start_count >= 1);
    assert(game.map.resource_spawn_count == game.resource_count);
    assert(game.building_count >= 1);

    int start0_tx = -1;
    int start0_ty = -1;
    for (int i = 0; i < game.map.player_start_count; ++i)
    {
        if (game.map.player_starts[i].player_slot == 0)
        {
            start0_tx = game.map.player_starts[i].tx;
            start0_ty = game.map.player_starts[i].ty;
            break;
        }
    }
    assert(start0_tx >= 0 && start0_ty >= 0);
    assert(game.buildings[0].tx == start0_tx);
    assert(game.buildings[0].ty == start0_ty);
}

static void test_tech_scene_blocks_world_orders(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    int start_tx = game.units[0].tx;
    int start_ty = game.units[0].ty;

    game.units[0].selected = true;
    game.input.has_move_order = true;
    game.input.move_tx = 11;
    game.input.move_ty = 5;

    Game_StartMatch(&game);
    Game_ToggleScene(&game);  // to tech scene
    assert(game.active_scene == SCENE_TECH);

    Game_Update(&game, 1.0f / 60.0f);

    assert(!game.input.has_move_order);
    assert(game.units[0].movement.count == 0);
    assert(game.units[0].tx == start_tx && game.units[0].ty == start_ty);
}

static void test_multi_builder_prefers_distinct_approach_tiles(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    Game_StartMatch(&game);

    for (int i = 0; i < game.unit_count; ++i)
    {
        game.units[i].selected = false;
    }

    // Force both builders into the same origin tile to stress adjacent-target allocation.
    game.units[0].tx = 5; game.units[0].ty = 5;
    game.units[0].wx = 5 * TILE_SIZE; game.units[0].wy = 5 * TILE_SIZE;
    game.units[1].tx = 5; game.units[1].ty = 5;
    game.units[1].wx = 5 * TILE_SIZE; game.units[1].wy = 5 * TILE_SIZE;
    game.units[0].selected = true;
    game.units[1].selected = true;

    game.input.has_build_request = true;
    game.input.build_tx = 8;
    game.input.build_ty = 5;
    game.input.build_type = BUILDING_TYPE_HOUSE;
    Game_Update(&game, 1.0f / 60.0f);

    assert(game.building_count == 2);
    assert(game.units[0].target_building_id == 1);
    assert(game.units[1].target_building_id == 1);
    assert(game.units[0].movement.count > 0);
    assert(game.units[1].movement.count > 0);

    int u0_last_tx = -1, u0_last_ty = -1;
    int u1_last_tx = -1, u1_last_ty = -1;
    get_movement_last_tile(&game.units[0], &u0_last_tx, &u0_last_ty);
    get_movement_last_tile(&game.units[1], &u1_last_tx, &u1_last_ty);

    assert(u0_last_tx != u1_last_tx || u0_last_ty != u1_last_ty);
}

static void test_two_gatherers_both_complete_dropoff_cycles(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    Game_StartMatch(&game);

    // Isolate the scenario from combat noise.
    for (int i = 0; i < game.unit_count; ++i)
    {
        if (game.units[i].owner_id != 0)
        {
            game.units[i].active = false;
        }
        game.units[i].selected = false;
    }

    // Put one wood node near base for repeated gather/dropoff loops.
    game.resources[0].active = true;
    game.resources[0].type = RESOURCE_TYPE_WOOD;
    game.resources[0].amount = 500;
    game.resources[0].tx = 6;
    game.resources[0].ty = 2;
    Map_SetOccupied(&game.map, 6, 2, true);

    // Start both villagers from the same tile to maximize crowding.
    game.units[0].tx = 6; game.units[0].ty = 6;
    game.units[0].wx = 6 * TILE_SIZE; game.units[0].wy = 6 * TILE_SIZE;
    game.units[1].tx = 6; game.units[1].ty = 6;
    game.units[1].wx = 6 * TILE_SIZE; game.units[1].wy = 6 * TILE_SIZE;
    game.units[0].selected = true;
    game.units[1].selected = true;

    game.input.has_gather_order = true;
    game.input.gather_resource_id = 0;
    Game_Update(&game, 1.0f / 60.0f);

    int deposit_cycles[2] = {0, 0};
    int prev_carry[2] = {0, 0};
    for (int step = 0; step < 1200; ++step)
    {
        Game_Update(&game, 1.0f / 30.0f);

        for (int u = 0; u < 2; ++u)
        {
            int carry = game.units[u].carry_amount;
            if (prev_carry[u] > 0 && carry == 0)
            {
                deposit_cycles[u]++;
            }
            prev_carry[u] = carry;
        }
    }

    assert(deposit_cycles[0] > 0);
    assert(deposit_cycles[1] > 0);
}

static void test_manual_dropoff_order_deposits_existing_carried_resources(void)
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

    Unit *worker = &game.units[0];
    worker->selected = true;
    worker->carry_resource_type = RESOURCE_TYPE_WOOD;
    worker->carry_amount = 20;
    worker->task = UNIT_TASK_IDLE;
    worker->target_resource_id = -1;

    Building *tc = &game.buildings[0];
    assert(tc->active);
    int wood_before = game.players[0].stockpile.wood;

    game.input.has_dropoff_order = true;
    game.input.dropoff_building_id = tc->id;
    Game_Update(&game, 1.0f / 60.0f);

    bool deposited = false;
    for (int step = 0; step < 400; ++step)
    {
        Game_Update(&game, 1.0f / 30.0f);
        if (worker->carry_amount == 0)
        {
            deposited = true;
            break;
        }
    }

    assert(deposited);
    assert(game.players[0].stockpile.wood == wood_before + 20);
    assert(worker->task == UNIT_TASK_IDLE);
}

static void test_two_builders_joint_construction_completes_faster(void)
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
        game.units[i].selected = false;
    }

    // Start both builders already on adjacent ring tiles.
    game.units[0].tx = 7; game.units[0].ty = 5;
    game.units[0].wx = 7 * TILE_SIZE; game.units[0].wy = 5 * TILE_SIZE;
    game.units[1].tx = 7; game.units[1].ty = 6;
    game.units[1].wx = 7 * TILE_SIZE; game.units[1].wy = 6 * TILE_SIZE;
    game.units[0].selected = true;
    game.units[1].selected = true;

    game.input.has_build_request = true;
    game.input.build_tx = 8;
    game.input.build_ty = 5;
    game.input.build_type = BUILDING_TYPE_HOUSE;
    Game_Update(&game, 1.0f / 60.0f);

    assert(game.building_count == 2);
    assert(game.units[0].target_building_id == 1);
    assert(game.units[1].target_building_id == 1);

    bool unit0_building = false;
    bool unit1_building = false;
    bool finished_early = false;
    float elapsed = 0.0f;
    const float dt = 1.0f / 30.0f;
    while (elapsed < 3.2f)
    {
        Game_Update(&game, dt);
        elapsed += dt;

        unit0_building = unit0_building || (game.units[0].task == UNIT_TASK_BUILDING);
        unit1_building = unit1_building || (game.units[1].task == UNIT_TASK_BUILDING);
        if (!game.buildings[1].under_construction)
        {
            finished_early = true;
            break;
        }
    }

    assert(unit0_building);
    assert(unit1_building);
    assert(finished_early);
}

static void test_two_attackers_do_not_deadlock_behind_each_other(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    Game_StartMatch(&game);

    int attacker_ids[2] = {-1, -1};
    int enemy_id = -1;
    for (int i = 0, a = 0; i < game.unit_count; ++i)
    {
        if (!game.units[i].active)
        {
            continue;
        }
        if (game.units[i].owner_id == 0 && a < 2)
        {
            attacker_ids[a++] = i;
        }
        if (game.units[i].owner_id == 1 && enemy_id < 0)
        {
            enemy_id = i;
        }
    }
    assert(attacker_ids[0] >= 0 && attacker_ids[1] >= 0);
    assert(enemy_id >= 0);

    for (int i = 0; i < game.unit_count; ++i)
    {
        game.units[i].selected = false;
        if (i != attacker_ids[0] && i != attacker_ids[1] && i != enemy_id)
        {
            game.units[i].active = false;
        }
    }

    Unit *a0 = &game.units[attacker_ids[0]];
    Unit *a1 = &game.units[attacker_ids[1]];
    Unit *enemy = &game.units[enemy_id];

    a0->tx = 10; a0->ty = 10; a0->wx = 10 * TILE_SIZE; a0->wy = 10 * TILE_SIZE;
    a1->tx = 9;  a1->ty = 10; a1->wx = 9 * TILE_SIZE;  a1->wy = 10 * TILE_SIZE;
    enemy->tx = 13; enemy->ty = 10; enemy->wx = 13 * TILE_SIZE; enemy->wy = 10 * TILE_SIZE;

    a0->selected = true;
    a1->selected = true;
    int start_a0_tx = a0->tx;
    int start_a1_tx = a1->tx;
    int start_enemy_hp = enemy->health;

    game.input.has_attack_order = true;
    game.input.attack_target_unit_id = enemy_id;
    Game_Update(&game, 1.0f / 60.0f);

    bool a0_progressed = false;
    bool a1_progressed = false;
    bool enemy_took_damage = false;
    for (int step = 0; step < 1200; ++step)
    {
        Game_Update(&game, 1.0f / 30.0f);
        if (enemy->health < start_enemy_hp)
        {
            enemy_took_damage = true;
        }
        if (a0->tx != start_a0_tx || a0->attack_cooldown_remaining > 0.0f)
        {
            a0_progressed = true;
        }
        if (a1->tx != start_a1_tx || a1->attack_cooldown_remaining > 0.0f)
        {
            a1_progressed = true;
        }
        if (enemy_took_damage && a0_progressed && a1_progressed)
        {
            break;
        }
    }

    assert(enemy_took_damage);
    assert(a0_progressed);
    assert(a1_progressed);
}

void Test_GameIntegration_Run(void)
{
    test_build_assist_reassigns_builder_immediately();
    test_enemy_units_use_default_combat_stats();
    test_training_queue_deterministic_multi_spawn();
    test_age_up_requires_prerequisite_buildings();
    test_age_up_request_spends_resources_and_completes();
    test_logistics_research_spends_and_applies_bonus();
    test_hand_cart_requires_logistics_and_increases_gather_bonus();
    test_storage_pit_build_is_age_gated();
    test_pack_frames_increases_carry_capacity_for_existing_and_new_units();
    test_town_center_rally_on_resource_starts_gathering_after_spawn();
    test_game_init_uses_map_authored_spawns();
    test_scene_toggle_roundtrip();
    test_editor_scene_entry_and_return_to_menu();
    test_start_match_with_map_stem_loads_requested_map();
    test_start_match_with_map_stem_rejects_missing_map();
    test_tech_scene_blocks_world_orders();
    test_multi_builder_prefers_distinct_approach_tiles();
    test_two_gatherers_both_complete_dropoff_cycles();
    test_manual_dropoff_order_deposits_existing_carried_resources();
    test_two_builders_joint_construction_completes_faster();
    test_two_attackers_do_not_deadlock_behind_each_other();
}
