#include <assert.h>
#include <stdint.h>

#include "../src/core/sim_rng.h"

static void test_rng_sequence_is_reproducible_for_same_seed(void)
{
    uint32_t a = 0;
    uint32_t b = 0;
    SimRng_Seed(&a, 12345u);
    SimRng_Seed(&b, 12345u);

    for (int i = 0; i < 64; ++i)
    {
        assert(SimRng_NextU32(&a) == SimRng_NextU32(&b));
    }
}

static void test_rng_float_and_range_are_bounded(void)
{
    uint32_t state = 0;
    SimRng_Seed(&state, 7u);

    for (int i = 0; i < 128; ++i)
    {
        float v = SimRng_NextFloat01(&state);
        assert(v >= 0.0f);
        assert(v <= 1.0f);

        int ranged = SimRng_RangeInclusive(&state, 3, 9);
        assert(ranged >= 3);
        assert(ranged <= 9);
    }
}

void Test_SimRng_Run(void)
{
    test_rng_sequence_is_reproducible_for_same_seed();
    test_rng_float_and_range_are_bounded();
}
