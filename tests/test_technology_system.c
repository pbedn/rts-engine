#include <assert.h>
#include <stddef.h>

#include "../src/game/game.h"
#include "../src/game/technology_system.h"

static void test_building_unlock_query_reflects_age_gate(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    Game_StartMatch(&game);

    const char *reason = NULL;
    assert(!TechnologySystem_IsBuildingUnlocked(&game, 0, BUILDING_TYPE_STORAGE_PIT, &reason));
    assert(reason != NULL);

    game.players[0].age = PLAYER_AGE_2;
    assert(TechnologySystem_IsBuildingUnlocked(&game, 0, BUILDING_TYPE_STORAGE_PIT, &reason));
}

static void test_unit_unlock_query_for_villager_default(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    Game_StartMatch(&game);

    const char *reason = NULL;
    assert(TechnologySystem_IsUnitUnlocked(&game, 0, UNIT_TYPE_VILLAGER, &reason));
    assert(reason != NULL);
}

void Test_TechnologySystem_Run(void)
{
    test_building_unlock_query_reflects_age_gate();
    test_unit_unlock_query_for_villager_default();
}
