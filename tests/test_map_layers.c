#include <assert.h>

#include "test_common.h"

static void test_map_header_defaults_match_constants(void)
{
    Map map;
    make_empty_map(&map);

    assert(map.header.version == 1);
    assert(map.header.width == MAP_WIDTH);
    assert(map.header.height == MAP_HEIGHT);
    assert(map.header.tile_size == TILE_SIZE);
}

static void test_static_flags_control_walkable_and_buildable(void)
{
    Map map;
    make_empty_map(&map);

    assert(Map_IsWalkableStatic(&map, 2, 2));
    assert(Map_IsBuildableStatic(&map, 2, 2));

    Map_SetTerrainType(&map, 2, 2, MAP_TERRAIN_WATER);
    assert(!Map_IsWalkableStatic(&map, 2, 2));
    assert(!Map_IsBuildableStatic(&map, 2, 2));
    assert(Map_GetMoveCostStatic(&map, 2, 2) == 255);

    Map_SetTerrainFlags(&map, 2, 2, MAP_TILEFLAG_WALKABLE | MAP_TILEFLAG_RESOURCE_ALLOWED);
    Map_SetMoveCost(&map, 2, 2, 3);
    assert(Map_IsWalkableStatic(&map, 2, 2));
    assert(!Map_IsBuildableStatic(&map, 2, 2));
    assert(Map_GetMoveCostStatic(&map, 2, 2) == 3);
}

static void test_runtime_blockers_stack_and_clear_without_desync(void)
{
    Map map;
    make_empty_map(&map);

    assert(!Map_IsBlockedRuntime(&map, 4, 4));
    Map_SetBuildingBlocked(&map, 4, 4, true);
    assert(Map_IsBlockedRuntime(&map, 4, 4));
    assert(Map_IsOccupied(&map, 4, 4));

    Map_SetResourceBlocked(&map, 4, 4, true);
    Map_SetBuildingBlocked(&map, 4, 4, false);
    assert(Map_IsBlockedRuntime(&map, 4, 4));
    assert(Map_IsOccupied(&map, 4, 4));

    Map_SetResourceBlocked(&map, 4, 4, false);
    assert(!Map_IsBlockedRuntime(&map, 4, 4));
    assert(!Map_IsOccupied(&map, 4, 4));

    Map_SetBuildingBlocked(&map, 8, 8, true);
    Map_SetResourceBlocked(&map, 10, 8, true);
    Map_ClearRuntimeBlockers(&map);
    assert(!Map_IsBlockedRuntime(&map, 8, 8));
    assert(!Map_IsBlockedRuntime(&map, 10, 8));
}

static void test_authored_entities_add_and_clear(void)
{
    Map map;
    make_empty_map(&map);

    assert(Map_AddPlayerStart(&map, 0, 4, 4));
    assert(Map_AddPlayerStart(&map, 1, 10, 10));
    assert(map.player_start_count == 2);
    assert(map.player_starts[0].tx == 4 && map.player_starts[1].ty == 10);

    assert(Map_AddResourceSpawn(&map, 6, 6, 1, 200));
    assert(map.resource_spawn_count == 1);
    assert(map.resource_spawns[0].amount == 200);

    assert(!Map_AddPlayerStart(&map, 2, 1, 1));
    assert(!Map_AddResourceSpawn(&map, 1, 1, 0, 0));

    Map_ClearAuthoredEntities(&map);
    assert(map.player_start_count == 0);
    assert(map.resource_spawn_count == 0);
}

void Test_MapLayers_Run(void)
{
    test_map_header_defaults_match_constants();
    test_static_flags_control_walkable_and_buildable();
    test_runtime_blockers_stack_and_clear_without_desync();
    test_authored_entities_add_and_clear();
}
