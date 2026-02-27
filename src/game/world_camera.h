#ifndef WORLD_CAMERA_H
#define WORLD_CAMERA_H

#include "raylib.h"

/*
    World camera abstraction for gameplay-space view handling.

    This layer keeps camera math separate from input/render systems so future
    panning/zoom constraints can be implemented in one place.
*/
typedef struct
{
    float world_x;
    float world_y;
    float zoom;
    float virtual_origin_x;
    float virtual_origin_y;
    int viewport_w;
    int viewport_h;
} WorldCamera;

void WorldCamera_Init(WorldCamera *camera);
void WorldCamera_SetViewport(WorldCamera *camera, int width, int height);
void WorldCamera_SetZoom(WorldCamera *camera, float zoom);
void WorldCamera_SetVirtualOrigin(WorldCamera *camera, float x, float y);
void WorldCamera_SetWorldPosition(WorldCamera *camera, float world_x, float world_y);
void WorldCamera_ClampToBounds(WorldCamera *camera, Rectangle world_bounds);
Rectangle WorldCamera_GetViewRect(const WorldCamera *camera);
Vector2 WorldCamera_VirtualToWorld(const WorldCamera *camera, Vector2 virtual_point);
Vector2 WorldCamera_WorldToVirtual(const WorldCamera *camera, Vector2 world_point);

#endif
