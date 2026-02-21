#ifndef BUILDING_H
#define BUILDING_H

#include <stdbool.h>

typedef struct
{
    int id;
    bool active;
    int owner_id;
    int tx;
    int ty;
    int width;
    int height;
    int pop_cap_bonus;
} Building;

void Building_Init(
    Building *building,
    int id,
    int owner_id,
    int tx,
    int ty,
    int width,
    int height,
    int pop_cap_bonus
);

#endif
