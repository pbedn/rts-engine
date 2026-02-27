/*
    Deterministic simulation RNG primitives.
*/
#include "sim_rng.h"

void SimRng_Seed(uint32_t *state, uint32_t seed)
{
    if (!state)
    {
        return;
    }

    // Avoid zero lock-in conventions in downstream usage.
    *state = (seed == 0u) ? 1u : seed;
}

uint32_t SimRng_NextU32(uint32_t *state)
{
    if (!state)
    {
        return 0u;
    }

    // Numerical Recipes LCG constants.
    *state = (*state * 1664525u) + 1013904223u;
    return *state;
}

float SimRng_NextFloat01(uint32_t *state)
{
    uint32_t value = SimRng_NextU32(state);
    return (float)value / 4294967295.0f;
}

int SimRng_RangeInclusive(uint32_t *state, int min_value, int max_value)
{
    if (min_value > max_value)
    {
        int tmp = min_value;
        min_value = max_value;
        max_value = tmp;
    }

    uint32_t span = (uint32_t)(max_value - min_value + 1);
    if (span == 0u)
    {
        return min_value;
    }

    uint32_t raw = SimRng_NextU32(state);
    return min_value + (int)(raw % span);
}
