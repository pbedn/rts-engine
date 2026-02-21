#include <assert.h>

#include "raylib.h"
#include "test_common.h"
#include "../src/core/coords.h"

static void test_map_inside_walkable_and_occupied_edges(void)
{
    Map map;
    make_empty_map(&map);

    assert(Map_IsInside(&map, 0, 0));
    assert(Map_IsInside(&map, MAP_WIDTH - 1, MAP_HEIGHT - 1));
    assert(!Map_IsInside(&map, -1, 0));
    assert(!Map_IsInside(&map, 0, MAP_HEIGHT));

    // Out-of-bounds occupancy is treated as blocked by design.
    assert(Map_IsOccupied(&map, -1, 0));
    assert(Map_IsOccupied(&map, MAP_WIDTH, 0));
}

static void test_map_set_occupied_bounds_guard(void)
{
    Map map;
    make_empty_map(&map);

    Map_SetOccupied(&map, 3, 3, true);
    assert(Map_IsOccupied(&map, 3, 3));

    // Must not crash or mutate valid tiles.
    Map_SetOccupied(&map, -1, 3, true);
    Map_SetOccupied(&map, MAP_WIDTH, 3, true);
    assert(Map_IsOccupied(&map, 3, 3));
}

static void test_coords_apply_world_origin_offset(void)
{
    Vector2 world = Map_TileToWorld(2, 3);
    assert((int)world.x == WORLD_ORIGIN_X + 2 * TILE_SIZE);
    assert((int)world.y == WORLD_ORIGIN_Y + 3 * TILE_SIZE);

    Vector2 tile = Map_WorldToTile(world.x + 1.0f, world.y + 1.0f);
    assert((int)tile.x == 2);
    assert((int)tile.y == 3);

    // Coordinates above top panel should map to negative tile y.
    Vector2 hud = Map_WorldToTile(10.0f, (float)(WORLD_ORIGIN_Y - TILE_SIZE));
    assert((int)hud.y < 0);
}

void Test_MapAndCoords_Run(void)
{
    test_map_inside_walkable_and_occupied_edges();
    test_map_set_occupied_bounds_guard();
    test_coords_apply_world_origin_offset();
}
