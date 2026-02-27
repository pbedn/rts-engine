/*
    Player-state initialization and progression bookkeeping.
*/
#include "player.h"

void Player_Init(PlayerState *player, int id, int starting_pop_cap)
{
    player->id = id;
    player->active = true;
    player->defeated = false;
    player->stockpile = (ResourceStockpile){0};
    player->population_used = 0;
    player->population_cap = starting_pop_cap;
    player->population_cap_bonus_tech = 0;
    player->carry_capacity_bonus_tech = 0;
    for (int i = 0; i < RESOURCE_TYPE_COUNT; ++i)
    {
        player->gather_bonus_per_cycle[i] = 0;
    }
    player->age = PLAYER_AGE_1;
    player->age_up_in_progress = false;
    player->age_up_progress_seconds = 0.0f;
    player->age_up_total_seconds = 0.0f;
    for (int i = 0; i < TECHNOLOGY_COUNT; ++i)
    {
        player->tech_available[i] = false;
        player->researched[i] = false;
    }
    player->research_in_progress = false;
    player->active_research = TECHNOLOGY_NONE;
    player->research_progress_seconds = 0.0f;
    player->research_total_seconds = 0.0f;
}
