#ifndef ORDER_SYSTEM_H
#define ORDER_SYSTEM_H

#include "../core/gamestate.h"

// Player order translation layer for unit selection, move, gather and attack.
void OrderSystem_ApplySelection(GameState *game);
void OrderSystem_HandleMoveOrder(GameState *game);
void OrderSystem_HandleGatherOrder(GameState *game);
void OrderSystem_HandleDropoffOrder(GameState *game);
void OrderSystem_HandleAttackOrder(GameState *game);

#endif
