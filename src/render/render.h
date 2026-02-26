#ifndef RENDER_H
#define RENDER_H

#include "../core/gamestate.h"

// Renderer lifecycle + drawing entry points. Never mutate simulation state here.
void Render_Init(void);
void Render_Shutdown(void);
void Render_Draw(GameState *game);
void Render_DrawPathDebug(const GameState *game);

#endif
