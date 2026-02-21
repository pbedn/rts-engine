/*
    Technology system (Phase 5.1 foundation).

    What:
    - handles player age-up request and timed completion.

    How:
    - consumes one pending age-up intent per frame
    - validates resources + current age state
    - advances timer in deterministic simulation ticks
*/

#include "technology_system.h"
#include "constants.h"

static bool Technology_CanAgeUp(const GameState *game, int player_id);
static ResourceStockpile Technology_AgeUpCost(void);

void TechnologySystem_HandleAgeUpRequest(GameState *game)
{
    if (!game)
    {
        return;
    }

    int player_id = game->input.age_up_player_id;
    if (!Technology_CanAgeUp(game, player_id))
    {
        return;
    }

    PlayerState *player = &game->players[player_id];
    ResourceStockpile cost = Technology_AgeUpCost();
    GameState_SpendResources(game, player_id, &cost);
    player->age_up_in_progress = true;
    player->age_up_progress_seconds = 0.0f;
    player->age_up_total_seconds = AGE_UP_TIME_SECONDS;
}

void TechnologySystem_Update(GameState *game, float dt)
{
    if (!game)
    {
        return;
    }

    for (int i = 0; i < game->player_count; ++i)
    {
        PlayerState *player = &game->players[i];
        if (!player->active || !player->age_up_in_progress)
        {
            continue;
        }

        player->age_up_progress_seconds += dt;
        if (player->age_up_progress_seconds < player->age_up_total_seconds)
        {
            continue;
        }

        player->age_up_in_progress = false;
        player->age_up_progress_seconds = 0.0f;
        player->age_up_total_seconds = 0.0f;
        if (player->age < PLAYER_AGE_4)
        {
            player->age = (PlayerAge)((int)player->age + 1);
        }
    }
}

static bool Technology_CanAgeUp(const GameState *game, int player_id)
{
    if (!game || player_id < 0 || player_id >= game->player_count)
    {
        return false;
    }

    const PlayerState *player = &game->players[player_id];
    if (!player->active || player->defeated || player->age_up_in_progress || player->age >= PLAYER_AGE_4)
    {
        return false;
    }

    ResourceStockpile cost = Technology_AgeUpCost();
    return GameState_CanAfford(game, player_id, &cost);
}

static ResourceStockpile Technology_AgeUpCost(void)
{
    return (ResourceStockpile){
        .food = AGE_UP_FOOD_COST,
        .wood = AGE_UP_WOOD_COST,
        .stone = AGE_UP_STONE_COST,
        .gold = AGE_UP_GOLD_COST
    };
}
