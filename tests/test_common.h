#ifndef TEST_COMMON_H
#define TEST_COMMON_H

#include "../src/core/map.h"

static inline void make_empty_map(Map *map)
{
    Map_Init(map);

    for (int y = 0; y < MAP_HEIGHT; ++y)
    {
        for (int x = 0; x < MAP_WIDTH; ++x)
        {
            map->tiles[y][x].walkable = 1;
            map->tiles[y][x].occupied = 0;
        }
    }
}

#endif
