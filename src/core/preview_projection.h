#ifndef PREVIEW_PROJECTION_H
#define PREVIEW_PROJECTION_H

#include "raylib.h"
#include "map.h"

/*
    Computes screen-space offset for isometric preview so authored playable area
    is centered in the world viewport region.
*/
Vector2 PreviewProjection_GetIsoOffset(const Map *map);

#endif
