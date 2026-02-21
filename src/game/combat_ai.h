#ifndef COMBAT_AI_H
#define COMBAT_AI_H

#include "../core/gamestate.h"

// Enemy target acquisition and combat resolution updates.
void CombatAI_UpdateAI(GameState *game);
void CombatAI_UpdateCombat(GameState *game);

#endif
