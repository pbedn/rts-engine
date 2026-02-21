#include "gamestate.h"

bool GameState_CanIssueMove(const GameState *game, int target_tx, int target_ty)
{
    if (!Map_IsInside(&game->map, target_tx, target_ty))
    {
        return false;
    }

    if (!Map_IsWalkable(&game->map, target_tx, target_ty))
    {
        return false;
    }

    if (Map_IsOccupied(&game->map, target_tx, target_ty))
    {
        return false;
    }

    return true;
}

bool GameState_CanPlaceBuilding(
    const GameState *game,
    int origin_tx,
    int origin_ty,
    int width,
    int height
)
{
    if (width <= 0 || height <= 0)
    {
        return false;
    }

    for (int y = origin_ty; y < origin_ty + height; ++y)
    {
        for (int x = origin_tx; x < origin_tx + width; ++x)
        {
            if (!Map_IsInside(&game->map, x, y))
            {
                return false;
            }

            if (!Map_IsWalkable(&game->map, x, y))
            {
                return false;
            }

            if (Map_IsOccupied(&game->map, x, y))
            {
                return false;
            }
        }
    }

    return true;
}

int GameState_FindResourceAt(const GameState *game, int tx, int ty)
{
    for (int i = 0; i < game->resource_count; ++i)
    {
        const ResourceNode *resource = &game->resources[i];
        if (!resource->active)
        {
            continue;
        }

        if (resource->tx == tx && resource->ty == ty)
        {
            return i;
        }
    }

    return -1;
}

int GameState_FindUnitAt(const GameState *game, int tx, int ty)
{
    for (int i = 0; i < game->unit_count; ++i)
    {
        const Unit *unit = &game->units[i];
        if (!unit->active)
        {
            continue;
        }

        if (unit->tx == tx && unit->ty == ty)
        {
            return i;
        }
    }

    return -1;
}

bool GameState_CanSpawnUnitForPlayer(const GameState *game, int player_id, int population_cost)
{
    if (player_id < 0 || player_id >= game->player_count)
    {
        return false;
    }

    if (population_cost <= 0)
    {
        return false;
    }

    const PlayerState *player = &game->players[player_id];
    if (!player->active || player->defeated)
    {
        return false;
    }

    return (player->population_used + population_cost) <= player->population_cap;
}

void GameState_RecalculatePlayers(GameState *game)
{
    for (int i = 0; i < game->player_count; ++i)
    {
        game->players[i].population_used = 0;
        game->players[i].population_cap = STARTING_POP_CAP;
    }

    for (int i = 0; i < game->building_count; ++i)
    {
        const Building *building = &game->buildings[i];
        if (!building->active)
        {
            continue;
        }

        if (building->owner_id < 0 || building->owner_id >= game->player_count)
        {
            continue;
        }

        game->players[building->owner_id].population_cap += building->pop_cap_bonus;
    }

    for (int i = 0; i < game->unit_count; ++i)
    {
        const Unit *unit = &game->units[i];
        if (!unit->active)
        {
            continue;
        }

        if (unit->owner_id < 0 || unit->owner_id >= game->player_count)
        {
            continue;
        }

        game->players[unit->owner_id].population_used += unit->population_cost;
    }
}

void GameState_UpdateDefeatStatus(GameState *game)
{
    for (int p = 0; p < game->player_count; ++p)
    {
        bool has_any_unit = false;
        bool has_any_building = false;

        for (int i = 0; i < game->unit_count; ++i)
        {
            const Unit *unit = &game->units[i];
            if (unit->active && unit->owner_id == p)
            {
                has_any_unit = true;
                break;
            }
        }

        for (int i = 0; i < game->building_count; ++i)
        {
            const Building *building = &game->buildings[i];
            if (building->active && building->owner_id == p)
            {
                has_any_building = true;
                break;
            }
        }

        game->players[p].defeated = !(has_any_unit || has_any_building);
    }
}

void GameState_PushCommandFeedback(
    GameState *game,
    CommandFeedbackType type,
    int tx,
    int ty,
    int target_unit_id,
    float ttl_seconds
)
{
    if (ttl_seconds <= 0.0f)
    {
        ttl_seconds = 0.01f;
    }

    game->command_feedback.active = true;
    game->command_feedback.type = type;
    game->command_feedback.tx = tx;
    game->command_feedback.ty = ty;
    game->command_feedback.target_unit_id = target_unit_id;
    game->command_feedback.ttl_seconds = ttl_seconds;
}

void GameState_UpdateCommandFeedback(GameState *game, float dt)
{
    if (!game->command_feedback.active)
    {
        return;
    }

    game->command_feedback.ttl_seconds -= dt;
    if (game->command_feedback.ttl_seconds > 0.0f)
    {
        return;
    }

    game->command_feedback.active = false;
    game->command_feedback.type = COMMAND_FEEDBACK_NONE;
    game->command_feedback.tx = 0;
    game->command_feedback.ty = 0;
    game->command_feedback.target_unit_id = -1;
    game->command_feedback.ttl_seconds = 0.0f;
}
