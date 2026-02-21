#include "building.h"

void Building_Init(
    Building *building,
    int id,
    int owner_id,
    int tx,
    int ty,
    int width,
    int height,
    int pop_cap_bonus
)
{
    building->id = id;
    building->active = true;
    building->owner_id = owner_id;
    building->tx = tx;
    building->ty = ty;
    building->width = width;
    building->height = height;
    building->pop_cap_bonus = pop_cap_bonus;
}
