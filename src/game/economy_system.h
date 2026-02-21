#ifndef ECONOMY_SYSTEM_H
#define ECONOMY_SYSTEM_H

#include "../core/gamestate.h"

// Worker task state machine: gather, carry and deposit resource flow.
void EconomySystem_UpdateResourceJobs(GameState *game, float dt);

#endif
