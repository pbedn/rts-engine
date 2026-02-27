#include <assert.h>
#include <math.h>

#include "raylib.h"
#include "test_common.h"
#include "../src/core/coords.h"
#include "../src/core/preview_projection.h"
#include "../src/game/world_camera.h"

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

static void test_isometric_projection_round_trip_centers(void)
{
    Vector2 iso = Map_TileToWorldProjected(4, 7, MAP_PROJECTION_ISOMETRIC_DIAMOND);

    assert((int)iso.x == WORLD_ORIGIN_X + (4 - 7) * TILE_SIZE);
    assert((int)iso.y == WORLD_ORIGIN_Y + (4 + 7) * (TILE_SIZE / 2));

    /* Sample near tile center to avoid edge ambiguity of diamond picks. */
    Vector2 tile = Map_WorldToTileProjected(
        iso.x,
        iso.y + (float)(TILE_SIZE / 2) + 0.5f,
        MAP_PROJECTION_ISOMETRIC_DIAMOND
    );
    assert((int)tile.x == 4);
    assert((int)tile.y == 7);
}

static void test_orthographic_projected_api_matches_legacy(void)
{
    Vector2 legacy_world = Map_TileToWorld(3, 2);
    Vector2 projected_world = Map_TileToWorldProjected(3, 2, MAP_PROJECTION_ORTHOGRAPHIC);
    assert(fabsf(legacy_world.x - projected_world.x) < 0.001f);
    assert(fabsf(legacy_world.y - projected_world.y) < 0.001f);

    Vector2 legacy_tile = Map_WorldToTile(123.0f, 222.0f);
    Vector2 projected_tile = Map_WorldToTileProjected(123.0f, 222.0f, MAP_PROJECTION_ORTHOGRAPHIC);
    assert((int)legacy_tile.x == (int)projected_tile.x);
    assert((int)legacy_tile.y == (int)projected_tile.y);
}

static void test_projection_screen_base_points_and_depth_keys(void)
{
    Vector2 ortho_base = Map_TileToScreenBaseProjected(2, 3, MAP_PROJECTION_ORTHOGRAPHIC);
    assert((int)ortho_base.x == WORLD_ORIGIN_X + 2 * TILE_SIZE + (TILE_SIZE / 2));
    assert((int)ortho_base.y == WORLD_ORIGIN_Y + 3 * TILE_SIZE + TILE_SIZE);

    Vector2 iso_origin = Map_TileToWorldProjected(2, 3, MAP_PROJECTION_ISOMETRIC_DIAMOND);
    Vector2 iso_base = Map_TileToScreenBaseProjected(2, 3, MAP_PROJECTION_ISOMETRIC_DIAMOND);
    assert((int)iso_base.x == (int)iso_origin.x);
    assert((int)iso_base.y == (int)iso_origin.y + TILE_SIZE);

    int d00 = Map_TileDepthKeyProjected(0, 0, MAP_PROJECTION_ISOMETRIC_DIAMOND);
    int d10 = Map_TileDepthKeyProjected(1, 0, MAP_PROJECTION_ISOMETRIC_DIAMOND);
    int d01 = Map_TileDepthKeyProjected(0, 1, MAP_PROJECTION_ISOMETRIC_DIAMOND);
    int d11 = Map_TileDepthKeyProjected(1, 1, MAP_PROJECTION_ISOMETRIC_DIAMOND);

    /* Same diagonal sum can tie on y, but next diagonal must be deeper. */
    assert(d10 != d01);
    assert(d11 > d10);
    assert(d11 > d01);
    assert(d10 > d00);
    assert(d01 > d00);
}

static void test_click_parity_orthographic_with_camera_zoom_and_pan(void)
{
    WorldCamera camera;
    WorldCamera_Init(&camera);
    WorldCamera_SetVirtualOrigin(&camera, 0.0f, 0.0f);
    WorldCamera_SetZoom(&camera, 1.75f);
    WorldCamera_SetWorldPosition(&camera, 320.0f, 240.0f);

    int tx = 9;
    int ty = 6;
    Vector2 world = Map_TileToWorldProjected(tx, ty, MAP_PROJECTION_ORTHOGRAPHIC);
    world.x += TILE_SIZE * 0.5f;
    world.y += TILE_SIZE * 0.5f;

    Vector2 screen = WorldCamera_WorldToVirtual(&camera, world);
    Vector2 world_back = WorldCamera_VirtualToWorld(&camera, screen);
    Vector2 tile = Map_WorldToTileProjected(world_back.x, world_back.y, MAP_PROJECTION_ORTHOGRAPHIC);

    assert((int)tile.x == tx);
    assert((int)tile.y == ty);
}

static void test_click_parity_isometric_with_camera_zoom_pan_and_offset(void)
{
    Map map;
    make_empty_map(&map);

    WorldCamera camera;
    WorldCamera_Init(&camera);
    WorldCamera_SetVirtualOrigin(&camera, 0.0f, 0.0f);
    WorldCamera_SetZoom(&camera, 1.40f);
    WorldCamera_SetWorldPosition(&camera, 280.0f, 180.0f);

    int tx = 11;
    int ty = 7;
    Vector2 off = PreviewProjection_GetIsoOffset(&map);
    Vector2 world = Map_TileToWorldProjected(tx, ty, MAP_PROJECTION_ISOMETRIC_DIAMOND);
    world.x += off.x;
    world.y += off.y + TILE_SIZE * 0.5f;

    Vector2 screen = WorldCamera_WorldToVirtual(&camera, world);
    Vector2 world_back = WorldCamera_VirtualToWorld(&camera, screen);
    world_back.x -= off.x;
    world_back.y -= off.y;
    Vector2 tile = Map_WorldToTileProjected(world_back.x, world_back.y, MAP_PROJECTION_ISOMETRIC_DIAMOND);

    assert((int)tile.x == tx);
    assert((int)tile.y == ty);
}

void Test_MapAndCoords_Run(void)
{
    test_map_inside_walkable_and_occupied_edges();
    test_map_set_occupied_bounds_guard();
    test_coords_apply_world_origin_offset();
    test_isometric_projection_round_trip_centers();
    test_orthographic_projected_api_matches_legacy();
    test_projection_screen_base_points_and_depth_keys();
    test_click_parity_orthographic_with_camera_zoom_and_pan();
    test_click_parity_isometric_with_camera_zoom_pan_and_offset();
}
