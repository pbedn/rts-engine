/*
    World camera math and coordinate conversion utilities.

    This module owns camera-space transforms only and stays independent from
    scene/HUD layout decisions.
*/
#include "world_camera.h"

/*
    Camera defaults to identity world->virtual mapping.

    Viewport is set to logical virtual size so camera math remains stable
    regardless of physical window size.
*/
void WorldCamera_Init(WorldCamera *camera)
{
    if (!camera)
    {
        return;
    }

    camera->world_x = 0.0f;
    camera->world_y = 0.0f;
    camera->zoom = 1.0f;
    camera->virtual_origin_x = 0.0f;
    camera->virtual_origin_y = 0.0f;
    camera->viewport_w = 1;
    camera->viewport_h = 1;
}

void WorldCamera_SetViewport(WorldCamera *camera, int width, int height)
{
    if (!camera)
    {
        return;
    }

    camera->viewport_w = (width > 1) ? width : 1;
    camera->viewport_h = (height > 1) ? height : 1;
}

void WorldCamera_SetZoom(WorldCamera *camera, float zoom)
{
    if (!camera)
    {
        return;
    }
    camera->zoom = (zoom > 0.001f) ? zoom : 1.0f;
}

void WorldCamera_SetVirtualOrigin(WorldCamera *camera, float x, float y)
{
    if (!camera)
    {
        return;
    }
    camera->virtual_origin_x = x;
    camera->virtual_origin_y = y;
}

void WorldCamera_SetWorldPosition(WorldCamera *camera, float world_x, float world_y)
{
    if (!camera)
    {
        return;
    }

    camera->world_x = world_x;
    camera->world_y = world_y;
}

/*
    Clamp camera so its visible rectangle stays within world bounds.

    If world is smaller than viewport, camera anchors to bounds minimum.
*/
void WorldCamera_ClampToBounds(WorldCamera *camera, Rectangle world_bounds)
{
    if (!camera)
    {
        return;
    }

    float min_x = world_bounds.x;
    float min_y = world_bounds.y;
    float max_x = world_bounds.x + world_bounds.width - camera->viewport_w;
    float max_y = world_bounds.y + world_bounds.height - camera->viewport_h;

    if (max_x < min_x)
    {
        max_x = min_x;
    }
    if (max_y < min_y)
    {
        max_y = min_y;
    }

    if (camera->world_x < min_x)
    {
        camera->world_x = min_x;
    }
    if (camera->world_x > max_x)
    {
        camera->world_x = max_x;
    }
    if (camera->world_y < min_y)
    {
        camera->world_y = min_y;
    }
    if (camera->world_y > max_y)
    {
        camera->world_y = max_y;
    }
}

Rectangle WorldCamera_GetViewRect(const WorldCamera *camera)
{
    if (!camera)
    {
        return (Rectangle){0};
    }

    return (Rectangle){
        camera->world_x,
        camera->world_y,
        (float)camera->viewport_w,
        (float)camera->viewport_h
    };
}

Vector2 WorldCamera_VirtualToWorld(const WorldCamera *camera, Vector2 virtual_point)
{
    if (!camera)
    {
        return virtual_point;
    }

    float zoom = (camera->zoom > 0.001f) ? camera->zoom : 1.0f;
    return (Vector2){
        camera->world_x + (virtual_point.x - camera->virtual_origin_x) / zoom,
        camera->world_y + (virtual_point.y - camera->virtual_origin_y) / zoom
    };
}

Vector2 WorldCamera_WorldToVirtual(const WorldCamera *camera, Vector2 world_point)
{
    if (!camera)
    {
        return world_point;
    }

    float zoom = (camera->zoom > 0.001f) ? camera->zoom : 1.0f;
    return (Vector2){
        camera->virtual_origin_x + (world_point.x - camera->world_x) * zoom,
        camera->virtual_origin_y + (world_point.y - camera->world_y) * zoom
    };
}
