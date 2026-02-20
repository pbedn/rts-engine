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
