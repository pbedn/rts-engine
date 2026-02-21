#ifndef RENDER_INTERNAL_H
#define RENDER_INTERNAL_H

#include "../core/gamestate.h"

void Render_DrawMatchScene(GameState *game);
void Render_DrawMenuScene(const GameState *game);
void Render_DrawEditorScene(const GameState *game);
void Render_DrawTechScene(const GameState *game);
void Render_DrawOptionsScene(const GameState *game);
void Render_DrawGameOverScene(const GameState *game);
void Render_DrawSceneSwitchButton(const GameState *game);

#endif
