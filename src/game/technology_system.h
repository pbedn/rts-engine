#ifndef TECHNOLOGY_SYSTEM_H
#define TECHNOLOGY_SYSTEM_H

#include "../core/gamestate.h"

// Handles age-up requests and progress updates.
void TechnologySystem_HandleAgeUpRequest(GameState *game);
void TechnologySystem_Update(GameState *game, float dt);

#endif
