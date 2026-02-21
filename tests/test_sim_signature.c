#include <assert.h>

#include "../src/game/game.h"
#include "../src/core/sim_signature.h"

static void test_signature_is_stable_for_identical_state(void)
{
    GameState a = (GameState){0};
    GameState b = (GameState){0};
    Game_Init(&a);
    Game_Init(&b);
    Game_StartMatch(&a);
    Game_StartMatch(&b);

    uint64_t sig_a = SimSignature_FromGameState(&a);
    uint64_t sig_b = SimSignature_FromGameState(&b);
    assert(sig_a == sig_b);
}

static void test_signature_changes_when_simulation_state_changes(void)
{
    GameState game = (GameState){0};
    Game_Init(&game);
    Game_StartMatch(&game);

    uint64_t before = SimSignature_FromGameState(&game);
    Game_RunTicks(&game, 20);
    uint64_t after = SimSignature_FromGameState(&game);

    assert(before != after);
}

void Test_SimSignature_Run(void)
{
    test_signature_is_stable_for_identical_state();
    test_signature_changes_when_simulation_state_changes();
}
