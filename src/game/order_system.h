#ifndef ORDER_SYSTEM_H
#define ORDER_SYSTEM_H

#include "../core/gamestate.h"

void OrderSystem_ApplySelection(GameState *game);
void OrderSystem_HandleMoveOrder(GameState *game);
void OrderSystem_HandleGatherOrder(GameState *game);
void OrderSystem_HandleAttackOrder(GameState *game);

#endif
