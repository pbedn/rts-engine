#include "player.h"

void Player_Init(PlayerState *player, int id, int starting_pop_cap)
{
    player->id = id;
    player->active = true;
    player->defeated = false;
    player->stockpile = (ResourceStockpile){0};
    player->population_used = 0;
    player->population_cap = starting_pop_cap;
    player->age = PLAYER_AGE_1;
    player->age_up_in_progress = false;
    player->age_up_progress_seconds = 0.0f;
    player->age_up_total_seconds = 0.0f;
}
