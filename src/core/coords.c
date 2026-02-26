#include <math.h>
#include "raylib.h"

#include "coords.h"
#include "../game/constants.h"

static int Map_IsoTileWidth(void)
{
    return TILE_SIZE;
}

static int Map_IsoTileHeight(void)
{
    int h = TILE_SIZE / 2;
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
