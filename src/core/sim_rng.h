#ifndef SIM_RNG_H
#define SIM_RNG_H

#include <stdint.h>

/*
    Deterministic simulation RNG.

    What:
    - small explicit RNG helpers for simulation systems
    - state is caller-owned, no global mutable RNG

    How:
    - 32-bit LCG with fixed parameters for reproducible sequences
    - same seed + same call order => same values
*/

void SimRng_Seed(uint32_t *state, uint32_t seed);
uint32_t SimRng_NextU32(uint32_t *state);
float SimRng_NextFloat01(uint32_t *state);
int SimRng_RangeInclusive(uint32_t *state, int min_value, int max_value);

#endif
