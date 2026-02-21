#ifndef SCENE_MANAGER_H
#define SCENE_MANAGER_H

#include "../core/gamestate.h"

void SceneManager_Init(GameState *game);
bool SceneManager_BeginFrame(GameState *game);
void SceneManager_Toggle(GameState *game);

#endif
