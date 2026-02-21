#ifndef GAME_H
#define GAME_H

#include "../core/gamestate.h"

void Game_Init(GameState *game);
void Game_ProcessInput(GameState *game);
void Game_UpdateFrame(GameState *game, float frame_dt);
void Game_RunTicks(GameState *game, int tick_count);
void Game_Update(GameState *game, float dt);
void Game_Render(GameState *game);
void Game_ToggleScene(GameState *game);
void Game_OpenMenu(GameState *game);
void Game_OpenEditor(GameState *game);
void Game_StartMatch(GameState *game);
bool Game_StartMatchWithMapStem(GameState *game, const char *map_stem);

#endif
