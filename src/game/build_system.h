#ifndef BUILD_SYSTEM_H
#define BUILD_SYSTEM_H

#include "../core/gamestate.h"

// Building placement, construction, assist/cancel and training queue orchestration.
void BuildSystem_HandleBuildRequest(GameState *game);
void BuildSystem_HandleCancelBuildRequest(GameState *game);
void BuildSystem_HandleBuildAssistRequest(GameState *game);
void BuildSystem_HandleRallyOrder(GameState *game);
void BuildSystem_HandleTrainRequest(GameState *game);
void BuildSystem_UpdateConstruction(GameState *game, float dt);
void BuildSystem_UpdateTrainingQueues(GameState *game, float dt);

#endif
