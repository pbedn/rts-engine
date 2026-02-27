/*
    Coordinate conversion utilities for map/world projection modes.
*/
#include "coords.h"

#include <math.h>
#include "raylib.h"
#include "../game/constants.h"

static int Map_IsoTileWidth(void)
{
    return TILE_SIZE * 2;
}

static int Map_IsoTileHeight(void)
{
    int h = TILE_SIZE;
    if (h < 1)
    {
        h = 1;
    }
    return h;
}

Vector2 Map_TileToWorldProjected(int tx, int ty, MapProjectionMode projection)
{
    Vector2 pos;
    if (projection == MAP_PROJECTION_ISOMETRIC_DIAMOND)
    {
        const float half_w = (float)Map_IsoTileWidth() * 0.5f;
        const float half_h = (float)Map_IsoTileHeight() * 0.5f;
        pos.x = (float)WORLD_ORIGIN_X + ((float)(tx - ty) * half_w);
        pos.y = (float)WORLD_ORIGIN_Y + ((float)(tx + ty) * half_h);
        return pos;
    }

    pos.x = (float)WORLD_ORIGIN_X + (float)(tx * TILE_SIZE);
    pos.y = (float)WORLD_ORIGIN_Y + (float)(ty * TILE_SIZE);
    return pos;
}

Vector2 Map_WorldToTileProjected(float wx, float wy, MapProjectionMode projection)
{
    Vector2 tile;
    if (projection == MAP_PROJECTION_ISOMETRIC_DIAMOND)
    {
        const float half_w = (float)Map_IsoTileWidth() * 0.5f;
        const float half_h = (float)Map_IsoTileHeight() * 0.5f;
        const float local_x = wx - (float)WORLD_ORIGIN_X;
        const float local_y = wy - (float)WORLD_ORIGIN_Y;
        const float gx = local_x / half_w;
        const float gy = local_y / half_h;

        tile.x = floorf((gx + gy) * 0.5f);
        tile.y = floorf((gy - gx) * 0.5f);
        return tile;
    }

    tile.x = (int)((wx - WORLD_ORIGIN_X) / TILE_SIZE);
    tile.y = (int)((wy - WORLD_ORIGIN_Y) / TILE_SIZE);
    return tile;
}

Vector2 Map_TileToScreenBaseProjected(int tx, int ty, MapProjectionMode projection)
{
    Vector2 base = Map_TileToWorldProjected(tx, ty, projection);

    if (projection == MAP_PROJECTION_ISOMETRIC_DIAMOND)
    {
        base.y += (float)Map_IsoTileHeight();
        return base;
    }

    base.x += TILE_SIZE * 0.5f;
    base.y += TILE_SIZE;
    return base;
}

int Map_TileDepthKeyProjected(int tx, int ty, MapProjectionMode projection)
{
    Vector2 base = Map_TileToScreenBaseProjected(tx, ty, projection);

    /*
        Encode screen-space depth (y) with a small deterministic tie-breaker (x).
        This is sufficient for stable painter-order sorting of debug sprites.
    */
    int y_key = (int)floorf(base.y);
    int x_key = (int)floorf(base.x);
    return y_key * 4096 + (x_key & 4095);
}

/*
    Converts discrete tile coordinate to pixel space.
    This is required to separate logic from rendering.
*/
Vector2 Map_TileToWorld(int tx, int ty)
{
    return Map_TileToWorldProjected(tx, ty, MAP_PROJECTION_ORTHOGRAPHIC);
}

/*
    Converts pixel space into tile coordinate.
    Used for mouse click interpretation.
*/
Vector2 Map_WorldToTile(float wx, float wy)
{
    return Map_WorldToTileProjected(wx, wy, MAP_PROJECTION_ORTHOGRAPHIC);
}
