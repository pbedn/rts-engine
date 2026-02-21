#ifndef PLAYER_H
#define PLAYER_H

#include <stdbool.h>
#include "resource.h"

typedef struct
{
    int id;
    bool active;
    bool defeated;
    ResourceStockpile stockpile;
    int population_used;
    int population_cap;
} PlayerState;

void Player_Init(PlayerState *player, int id, int starting_pop_cap);

#endif
