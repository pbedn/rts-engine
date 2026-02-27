#include <assert.h>
#include "../src/game/world_camera.h"

static void test_identity_projection_conversions(void)
{
    WorldCamera camera;
    WorldCamera_Init(&camera);

    Vector2 world = WorldCamera_VirtualToWorld(&camera, (Vector2){120.0f, 45.0f});
    assert((int)world.x == 120);
    assert((int)world.y == 45);

    Vector2 virtual = WorldCamera_WorldToVirtual(&camera, (Vector2){320.0f, 200.0f});
    assert((int)virtual.x == 320);
    assert((int)virtual.y == 200);
}

static void test_offset_projection_conversions(void)
{
    WorldCamera camera;
    WorldCamera_Init(&camera);
    WorldCamera_SetWorldPosition(&camera, 64.0f, 96.0f);

    Vector2 world = WorldCamera_VirtualToWorld(&camera, (Vector2){10.0f, 20.0f});
    assert((int)world.x == 74);
    assert((int)world.y == 116);

    Vector2 virtual = WorldCamera_WorldToVirtual(&camera, (Vector2){90.0f, 150.0f});
    assert((int)virtual.x == 26);
    assert((int)virtual.y == 54);
}

static void test_clamp_to_bounds(void)
{
    WorldCamera camera;
    WorldCamera_Init(&camera);
    WorldCamera_SetViewport(&camera, 400, 300);

    Rectangle bounds = {50.0f, 100.0f, 1000.0f, 700.0f};
    WorldCamera_SetWorldPosition(&camera, -25.0f, 50.0f);
    WorldCamera_ClampToBounds(&camera, bounds);
    assert((int)camera.world_x == 50);
    assert((int)camera.world_y == 100);

    WorldCamera_SetWorldPosition(&camera, 9999.0f, 9999.0f);
    WorldCamera_ClampToBounds(&camera, bounds);
    assert((int)camera.world_x == 650);
    assert((int)camera.world_y == 500);
}

static void test_zoom_projection_conversions(void)
{
    WorldCamera camera;
    WorldCamera_Init(&camera);
    WorldCamera_SetWorldPosition(&camera, 100.0f, 200.0f);
    WorldCamera_SetZoom(&camera, 2.0f);

    Vector2 world = WorldCamera_VirtualToWorld(&camera, (Vector2){300.0f, 260.0f});
    assert((int)world.x == 250);
    assert((int)world.y == 330);

    Vector2 virtual = WorldCamera_WorldToVirtual(&camera, (Vector2){250.0f, 330.0f});
    assert((int)virtual.x == 300);
    assert((int)virtual.y == 260);
}

static void test_virtual_origin_projection_conversions(void)
{
    WorldCamera camera;
    WorldCamera_Init(&camera);
    WorldCamera_SetWorldPosition(&camera, 100.0f, 200.0f);
    WorldCamera_SetZoom(&camera, 2.0f);
    WorldCamera_SetVirtualOrigin(&camera, 0.0f, 56.0f);

    Vector2 world = WorldCamera_VirtualToWorld(&camera, (Vector2){300.0f, 260.0f});
    assert((int)world.x == 250);
    assert((int)world.y == 302);

    Vector2 virtual = WorldCamera_WorldToVirtual(&camera, (Vector2){250.0f, 302.0f});
    assert((int)virtual.x == 300);
    assert((int)virtual.y == 260);
}

void Test_WorldCamera_Run(void)
{
    test_identity_projection_conversions();
    test_offset_projection_conversions();
    test_clamp_to_bounds();
    test_zoom_projection_conversions();
    test_virtual_origin_projection_conversions();
}
