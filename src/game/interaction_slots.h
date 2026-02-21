#ifndef INTERACTION_SLOTS_H
#define INTERACTION_SLOTS_H

#include <stdbool.h>
#include "../core/gamestate.h"

/*
    Interaction slotting picks nearby border tiles around a target rectangle.

    Purpose:
    - avoid multi-unit pileups on the same approach tile
    - keep target interactions deterministic for gather/build/attack orders
*/

bool InteractionSlots_IsUnitIdleForOrder(const Unit *unit);
bool InteractionSlots_IsUnitAdjacentToRect(const Unit *unit, int tx, int ty, int width, int height);
bool InteractionSlots_IssueMoveAdjacentToRect(GameState *game, Unit *unit, int tx, int ty, int width, int height);

#endif
