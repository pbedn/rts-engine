#include "building.h"

void Building_Init(Building *building, int id, int tx, int ty, int width, int height)
{
    building->id = id;
    building->tx = tx;
    building->ty = ty;
    building->width = width;
    building->height = height;
}
