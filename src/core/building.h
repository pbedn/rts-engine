#ifndef BUILDING_H
#define BUILDING_H

typedef struct
{
    int id;
    int tx;
    int ty;
    int width;
    int height;
} Building;

void Building_Init(Building *building, int id, int tx, int ty, int width, int height);

#endif
