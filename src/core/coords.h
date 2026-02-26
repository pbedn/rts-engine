#include "raylib.h"

typedef enum
{
    MAP_PROJECTION_ORTHOGRAPHIC = 0,
    MAP_PROJECTION_ISOMETRIC_DIAMOND
} MapProjectionMode;

Vector2 Map_TileToWorld(int tx, int ty);
Vector2 Map_WorldToTile(float wx, float wy);

Vector2 Map_TileToWorldProjected(int tx, int ty, MapProjectionMode projection);
Vector2 Map_WorldToTileProjected(float wx, float wy, MapProjectionMode projection);
