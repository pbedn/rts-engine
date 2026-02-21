#ifndef TEST_COMMON_H
#define TEST_COMMON_H

#include "../src/core/map.h"

static inline void make_empty_map(Map *map)
{
    Map_Init(map);
}

#endif
