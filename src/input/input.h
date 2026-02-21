#ifndef INPUT_H
#define INPUT_H

#include "../core/gamestate.h"

// Reads keyboard/mouse and writes high-level intents into GameState input fields.
void Input_Process(GameState *game);

#endif
