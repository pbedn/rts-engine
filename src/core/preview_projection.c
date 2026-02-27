/*
    Helpers for deriving preview-space projection offsets and bounds.
*/
#include "preview_projection.h"

#include <float.h>
#include "coords.h"
#include "../game/constants.h"

static bool PreviewProjection_IsPlayableTile(const Map *map, int tx, int ty)
{
    if (!map || !Map_IsInside(map, tx, ty))
    {
        return false;
    }
    return Map_IsWalkableStatic(map, tx, ty) &&
           Map_IsBuildableStatic(map, tx, ty);
}

static void PreviewProjection_AccumulateDiamondBounds(
    int tx,
    int ty,
    float *min_x,
    float *max_x,
    float *min_y,
    float *max_y,
    bool *has_any
)
{
    Vector2 origin = Map_TileToWorldProjected(tx, ty, MAP_PROJECTION_ISOMETRIC_DIAMOND);
    float left = origin.x - (float)TILE_SIZE;
    float right = origin.x + (float)TILE_SIZE;
    float top = origin.y;
    float bottom = origin.y + (float)TILE_SIZE;

    if (!(*has_any))
    {
        *min_x = left;
        *max_x = right;
        *min_y = top;
        *max_y = bottom;
        *has_any = true;
        return;
    }

    if (left < *min_x) *min_x = left;
    if (right > *max_x) *max_x = right;
    if (top < *min_y) *min_y = top;
    if (bottom > *max_y) *max_y = bottom;
}

Vector2 PreviewProjection_GetIsoOffset(const Map *map)
{
    Vector2 offset = {0};
    if (!map)
    {
        return offset;
    }

    float min_x = FLT_MAX;
    float max_x = -FLT_MAX;
    float min_y = FLT_MAX;
    float max_y = -FLT_MAX;
    bool has_any = false;

    for (int y = 0; y < MAP_HEIGHT; ++y)
    {
        for (int x = 0; x < MAP_WIDTH; ++x)
        {
            if (!PreviewProjection_IsPlayableTile(map, x, y))
            {
                continue;
            }
            PreviewProjection_AccumulateDiamondBounds(
                x, y, &min_x, &max_x, &min_y, &max_y, &has_any
            );
        }
    }

    if (!has_any)
    {
        for (int y = 0; y < MAP_HEIGHT; ++y)
        {
            for (int x = 0; x < MAP_WIDTH; ++x)
            {
                PreviewProjection_AccumulateDiamondBounds(
                    x, y, &min_x, &max_x, &min_y, &max_y, &has_any
                );
            }
        }
    }

    float bounds_cx = (min_x + max_x) * 0.5f;
    float bounds_cy = (min_y + max_y) * 0.5f;

    float world_min_x = (float)WORLD_ORIGIN_X;
    float world_max_x = (float)WORLD_ORIGIN_X + (float)(MAP_WIDTH * TILE_SIZE);
    float world_min_y = (float)WORLD_ORIGIN_Y;
    float world_max_y = (float)WORLD_ORIGIN_Y + (float)(MAP_HEIGHT * TILE_SIZE);
    float world_cx = (world_min_x + world_max_x) * 0.5f;
    float world_cy = (world_min_y + world_max_y) * 0.5f;

    offset.x = world_cx - bounds_cx;
    offset.y = world_cy - bounds_cy;
    return offset;
}
