#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "../src/data/data_runtime.h"
#include "../src/core/unit.h"
#include "../src/core/building.h"
#include "../src/core/gamestate.h"
#include "../src/core/player.h"
#include "../src/game/technology_system.h"

static void write_file(const char *path, const char *text)
{
    FILE *f = fopen(path, "w");
    assert(f != NULL);
    fputs(text, f);
    fclose(f);
}

static void test_runtime_loader_overrides_gameplay_definitions(void)
{
    const char *dir = "/tmp/rts_data_runtime_test";
    mkdir(dir, 0700);

    write_file(
        "/tmp/rts_data_runtime_test/units.csv",
        "id,name,population_cost,max_health,attack_damage,attack_range_tiles,attack_cooldown_seconds,train_time_seconds,cost_food,cost_wood,cost_stone,cost_gold\n"
        "villager,Villager,1,321,17,1,0.5,6.0,33,0,0,0\n"
    );

    write_file(
        "/tmp/rts_data_runtime_test/buildings.csv",
        "id,name,width,height,min_age,pop_cap_bonus,build_time_seconds,cost_food,cost_wood,cost_stone,cost_gold,prerequisite\n"
        "town_center,Town Center,2,2,1,7,9.0,0,0,0,0,none\n"
        "house,House,2,2,1,4,3.0,0,22,0,0,town_center\n"
        "storage_pit,Storage Pit,2,2,3,0,4.0,0,44,0,0,town_center\n"
    );

    write_file(
        "/tmp/rts_data_runtime_test/technologies.csv",
        "id,name,min_age,prerequisite,cost_food,cost_wood,cost_stone,cost_gold,research_time_seconds,pop_cap_bonus,gather_bonus_all_resources,carry_capacity_bonus\n"
        "logistics,Logistics,2,none,101,51,0,0,11.0,9,0,0\n"
        "hand_cart,Hand Cart,3,logistics,202,102,20,0,12.0,0,2,0\n"
        "pack_frames,Pack Frames,3,hand_cart,303,103,30,0,13.0,0,0,6\n"
    );

    write_file(
        "/tmp/rts_data_runtime_test/game_rules.toml",
        "[simulation]\n"
        "fixed_dt_seconds = 0.05\n"
        "max_frame_seconds = 0.20\n"
        "max_steps_per_frame = 5\n"
        "\n"
        "[economy]\n"
        "unit_carry_capacity = 41\n"
        "gather_food = 5\n"
        "gather_wood = 6\n"
        "gather_stone = 7\n"
        "gather_gold = 8\n"
        "\n"
        "[ai]\n"
        "aggro_range_tiles = 6\n"
        "\n"
        "[age_up]\n"
        "time_seconds = 9.0\n"
        "age2_food = 11\n"
        "age2_wood = 12\n"
        "age2_stone = 13\n"
        "age2_gold = 14\n"
        "age3_food = 21\n"
        "age3_wood = 22\n"
        "age3_stone = 23\n"
        "age3_gold = 24\n"
        "age4_food = 31\n"
        "age4_wood = 32\n"
        "age4_stone = 33\n"
        "age4_gold = 34\n"
    );

    DataRuntime_ResetForTests();
    char error[256] = {0};
    assert(DataRuntime_LoadFromDirectory(dir, error, (int)sizeof(error)));

    const UnitTemplate *unit = Unit_GetTemplate(UNIT_TYPE_VILLAGER);
    assert(unit != NULL);
    assert(unit->max_health == 321);
    assert(unit->train_cost.food == 33);

    const BuildingBlueprint *building = Building_GetBlueprint(BUILDING_TYPE_STORAGE_PIT);
    assert(building != NULL);
    assert(building->min_age == 3);
    assert(building->cost.wood == 44);

    const GameRulesData *rules = DataRuntime_GetGameRules();
    assert(rules != NULL);
    assert(rules->fixed_dt_seconds == 0.05f);
    assert(rules->ai_aggro_range_tiles == 6);

    GameState game = {0};
    game.player_count = 1;
    Player_Init(&game.players[0], 0, 20);
    game.players[0].stockpile = (ResourceStockpile){ .food = 999, .wood = 999, .stone = 999, .gold = 999 };
    game.players[0].age = PLAYER_AGE_3;
    game.players[0].researched[TECHNOLOGY_LOGISTICS] = true;

    ResourceStockpile cost = {0};
    const char *reason = NULL;
    assert(TechnologySystem_QueryResearch(&game, 0, TECHNOLOGY_HAND_CART, &cost, &reason));
    assert(cost.food == 202);
    assert(cost.wood == 102);
    assert(cost.stone == 20);

    assert(DataRuntime_LoadFromDirectory("data", error, (int)sizeof(error)));

    unlink("/tmp/rts_data_runtime_test/units.csv");
    unlink("/tmp/rts_data_runtime_test/buildings.csv");
    unlink("/tmp/rts_data_runtime_test/technologies.csv");
    unlink("/tmp/rts_data_runtime_test/game_rules.toml");
    rmdir(dir);
}

void Test_DataRuntime_Run(void)
{
    test_runtime_loader_overrides_gameplay_definitions();
}
