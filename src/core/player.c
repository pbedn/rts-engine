#include "player.h"

void Player_Init(PlayerState *player, int id, int starting_pop_cap)
{
    player->id = id;
    player->active = true;
    player->defeated = false;
    player->stockpile = (ResourceStockpile){0};
    player->population_used = 0;
    player->population_cap = starting_pop_cap;
}
