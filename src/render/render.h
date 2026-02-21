#ifndef RENDER_H
#define RENDER_H

#include "../core/gamestate.h"

// Stateless drawing entry points. Never mutate simulation state here.
void Render_Draw(GameState *game);
void Render_DrawPathDebug(const GameState *game);

#endif
