#ifndef SCENE_MANAGER_H
#define SCENE_MANAGER_H

#include "../core/gamestate.h"

// Scene transitions and per-scene input clearing rules.
void SceneManager_Init(GameState *game);
bool SceneManager_BeginFrame(GameState *game);
void SceneManager_Toggle(GameState *game);
void SceneManager_OpenMenu(GameState *game);
void SceneManager_OpenEditor(GameState *game);
void SceneManager_OpenMatch(GameState *game);

#endif
