#include <assert.h>
#include <stddef.h>

#include "../src/game/game.h"
#include "../src/game/technology_system.h"

static void add_completed_building(
    GameState *game,
    BuildingType type,
    int tx,
    int ty,
    int pop_cap_bonus
)
{
    Building *building = &game->buildings[game->building_count];
    Building_Init(
        building,
        game->building_count,
        0,
        tx,
        ty,
        BUILDING_FOOTPRINT_W,
        BUILDING_FOOTPRINT_H,
        pop_cap_bonus,
        type,
        false,
        0.0f,
        -1
    );
    game->building_count++;
}

static void advance_until_no_ageup(GameState *game, int max_steps)
{
    for (int i = 0; i < max_steps && game->players[0].age_up_in_progress; ++i)
    {
        Game_Update(game, 1.0f / 30.0f);
    }
}

static void advance_until_no_research(GameState *game, int max_steps)
{
    for (int i = 0; i < max_steps && game->players[0].research_in_progress; ++i)
    {
        Game_Update(game, 1.0f / 30.0f);
    }
}

static void test_phase5_full_progression_chain_and_unlocks(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    Game_StartMatch(&game);

    game.players[0].stockpile.food = 10000;
    game.players[0].stockpile.wood = 10000;
    game.players[0].stockpile.stone = 10000;
    game.players[0].stockpile.gold = 10000;

    // Initial lock checks.
    const char *reason = NULL;
    assert(!TechnologySystem_IsBuildingUnlocked(&game, 0, BUILDING_TYPE_STORAGE_PIT, &reason));
    assert(reason != NULL);
    assert(!game.players[0].tech_available[TECHNOLOGY_LOGISTICS]);

    // Add prerequisites for age-up chain.
    add_completed_building(&game, BUILDING_TYPE_HOUSE, 3, 3, BUILDING_POP_CAP_BONUS);
    add_completed_building(&game, BUILDING_TYPE_HOUSE, 6, 3, BUILDING_POP_CAP_BONUS);

    // Age 1 -> Age 2.
    game.input.has_age_up_request = true;
    game.input.age_up_player_id = 0;
    Game_Update(&game, 1.0f / 60.0f);
    advance_until_no_ageup(&game, 4000);
    assert(game.players[0].age == PLAYER_AGE_2);

    // At age 2 storage pit is unlocked; Logistics becomes available.
    assert(TechnologySystem_IsBuildingUnlocked(&game, 0, BUILDING_TYPE_STORAGE_PIT, &reason));
    Game_Update(&game, 1.0f / 60.0f);
    assert(game.players[0].tech_available[TECHNOLOGY_LOGISTICS]);
    assert(!game.players[0].tech_available[TECHNOLOGY_HAND_CART]);

    // Build completed storage pit for age 3 prerequisite.
    add_completed_building(&game, BUILDING_TYPE_STORAGE_PIT, 9, 3, 0);

    // Age 2 -> Age 3.
    game.input.has_age_up_request = true;
    game.input.age_up_player_id = 0;
    Game_Update(&game, 1.0f / 60.0f);
    advance_until_no_ageup(&game, 4000);
    assert(game.players[0].age == PLAYER_AGE_3);

    // Research chain: Logistics -> Hand Cart -> Pack Frames.
    game.input.has_research_request = true;
    game.input.research_player_id = 0;
    game.input.research_type = TECHNOLOGY_LOGISTICS;
    Game_Update(&game, 1.0f / 60.0f);
    advance_until_no_research(&game, 4000);
    assert(game.players[0].researched[TECHNOLOGY_LOGISTICS]);

    game.input.has_research_request = true;
    game.input.research_player_id = 0;
    game.input.research_type = TECHNOLOGY_HAND_CART;
    Game_Update(&game, 1.0f / 60.0f);
    advance_until_no_research(&game, 4000);
    assert(game.players[0].researched[TECHNOLOGY_HAND_CART]);

    int carry_before = game.units[0].carry_capacity;
    game.input.has_research_request = true;
    game.input.research_player_id = 0;
    game.input.research_type = TECHNOLOGY_PACK_FRAMES;
    Game_Update(&game, 1.0f / 60.0f);
    advance_until_no_research(&game, 4000);
    assert(game.players[0].researched[TECHNOLOGY_PACK_FRAMES]);
    assert(game.units[0].carry_capacity == carry_before + RESEARCH_PACK_FRAMES_CARRY_BONUS);

    // Age 3 -> Age 4.
    game.input.has_age_up_request = true;
    game.input.age_up_player_id = 0;
    Game_Update(&game, 1.0f / 60.0f);
    advance_until_no_ageup(&game, 4000);
    assert(game.players[0].age == PLAYER_AGE_4);
}

void Test_Phase5Signoff_Run(void)
{
    test_phase5_full_progression_chain_and_unlocks();
}
