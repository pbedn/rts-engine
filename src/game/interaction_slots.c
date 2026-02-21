#include <stdlib.h>
#include "../core/command.h"
#include "interaction_slots.h"

static int InteractionSlots_CountTileReservations(const GameState *game, const Unit *self, int tx, int ty);

bool InteractionSlots_IsUnitIdleForOrder(const Unit *unit)
{
    if (!unit)
    {
        return false;
    }

    return !unit->moving &&
           (unit->movement.current_index >= unit->movement.count);
}

bool InteractionSlots_IsUnitAdjacentToRect(const Unit *unit, int tx, int ty, int width, int height)
{
    if (!unit)
    {
        return false;
    }

    if (unit->tx >= tx && unit->tx < tx + width &&
        unit->ty >= ty && unit->ty < ty + height)
    {
        return false;
    }

    return unit->tx >= tx - 1 && unit->tx <= tx + width &&
           unit->ty >= ty - 1 && unit->ty <= ty + height;
}

bool InteractionSlots_IssueMoveAdjacentToRect(GameState *game, Unit *unit, int tx, int ty, int width, int height)
{
    if (!game || !unit)
    {
        return false;
    }

    int best_tx = -1;
    int best_ty = -1;
    int best_score = 1000000000;

    for (int y = ty - 1; y <= ty + height; ++y)
    {
        for (int x = tx - 1; x <= tx + width; ++x)
        {
            bool border = (x == tx - 1) || (x == tx + width) ||
                          (y == ty - 1) || (y == ty + height);
            if (!border)
            {
                continue;
            }

            if (!Map_IsInside(&game->map, x, y))
            {
                continue;
            }

            // Terrain/buildings/resources are hard blockers.
            if (!Map_IsWalkableNow(&game->map, x, y))
            {
                continue;
            }

            // Never repath to current tile when chasing/approaching.
            if (x == unit->tx && y == unit->ty)
            {
                continue;
            }

            int dist = abs(unit->tx - x) + abs(unit->ty - y);
            int reservations = InteractionSlots_CountTileReservations(game, unit, x, y);
            int move_cost = Map_GetMoveCostStatic(&game->map, x, y);
            int tie = abs(unit->id - x) + abs((unit->id % MAP_HEIGHT) - y);

            // Deterministic score:
            // reservations dominate > distance > terrain cost > stable tie-break.
            int score = reservations * 4096 + dist * 2048 + move_cost * 64 + (tie % 256);
            if (score < best_score)
            {
                best_score = score;
                best_tx = x;
                best_ty = y;
            }
        }
    }

    if (best_tx < 0 || best_ty < 0)
    {
        return false;
    }

    Command_MoveUnit(
        unit,
        &game->map,
        best_tx,
        best_ty,
        &game->debug_last_path,
        game->debug_draw_pathfinding
    );
    return true;
}

static int InteractionSlots_CountTileReservations(const GameState *game, const Unit *self, int tx, int ty)
{
    int reservations = 0;
    for (int i = 0; i < game->unit_count; ++i)
    {
        const Unit *other = &game->units[i];
        if (!other->active || other == self)
        {
            continue;
        }

        if (other->tx == tx && other->ty == ty)
        {
            reservations += 2;
        }
        if (other->target_tx == tx && other->target_ty == ty)
        {
            reservations += 2;
        }
        if (other->movement.count > 0)
        {
            int dst = other->movement.count - 1;
            if (other->movement.tiles[dst][0] == tx && other->movement.tiles[dst][1] == ty)
            {
                reservations += 3;
            }
        }
    }

    return reservations;
}
