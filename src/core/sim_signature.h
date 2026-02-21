#ifndef SIM_SIGNATURE_H
#define SIM_SIGNATURE_H

#include <stdint.h>
#include "gamestate.h"

/*
    Deterministic simulation signature helper.

    What:
    - produces a stable 64-bit checksum for the current GameState snapshot.

    How:
    - mixes selected deterministic simulation fields in a fixed order.
    - intended for tests/replay validation, not cryptographic integrity.
*/

uint64_t SimSignature_FromGameState(const GameState *game);

#endif
