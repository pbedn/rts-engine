/*
    Deterministic whole-state signature utilities for regression checks.
*/
#include "sim_signature.h"

#include <string.h>

static uint64_t SimSignature_MixU32(uint64_t current, uint32_t value)
{
    current ^= (uint64_t)value + 0x9e3779b97f4a7c15ull + (current << 6) + (current >> 2);
    return current;
}

static uint32_t SimSignature_FloatBits(float value)
{
    uint32_t bits = 0u;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

uint64_t SimSignature_FromGameState(const GameState *game)
{
    if (!game)
    {
        return 0u;
    }

    uint64_t sig = 1469598103934665603ull;
    sig = SimSignature_MixU32(sig, game->sim_tick);
    sig = SimSignature_MixU32(sig, SimSignature_FloatBits(game->time));
    sig = SimSignature_MixU32(sig, game->sim_rng_state);
    sig = SimSignature_MixU32(sig, (uint32_t)game->unit_count);
    sig = SimSignature_MixU32(sig, (uint32_t)game->building_count);
    sig = SimSignature_MixU32(sig, (uint32_t)game->resource_count);

    for (int i = 0; i < game->unit_count; ++i)
    {
        const Unit *unit = &game->units[i];
        sig = SimSignature_MixU32(sig, (uint32_t)unit->id);
        sig = SimSignature_MixU32(sig, (uint32_t)(unit->active ? 1u : 0u));
        sig = SimSignature_MixU32(sig, (uint32_t)(unit->tx + 1024));
        sig = SimSignature_MixU32(sig, (uint32_t)(unit->ty + 1024));
        sig = SimSignature_MixU32(sig, SimSignature_FloatBits(unit->wx));
        sig = SimSignature_MixU32(sig, SimSignature_FloatBits(unit->wy));
        sig = SimSignature_MixU32(sig, (uint32_t)unit->movement.count);
        sig = SimSignature_MixU32(sig, (uint32_t)unit->movement.current_index);
        sig = SimSignature_MixU32(sig, (uint32_t)unit->task);
        sig = SimSignature_MixU32(sig, (uint32_t)unit->health);
        sig = SimSignature_MixU32(sig, (uint32_t)unit->carry_amount);
        sig = SimSignature_MixU32(sig, (uint32_t)(unit->moving ? 1u : 0u));
    }

    for (int i = 0; i < game->player_count; ++i)
    {
        const PlayerState *player = &game->players[i];
        sig = SimSignature_MixU32(sig, (uint32_t)player->stockpile.food);
        sig = SimSignature_MixU32(sig, (uint32_t)player->stockpile.wood);
        sig = SimSignature_MixU32(sig, (uint32_t)player->stockpile.stone);
        sig = SimSignature_MixU32(sig, (uint32_t)player->stockpile.gold);
        sig = SimSignature_MixU32(sig, (uint32_t)player->population_used);
        sig = SimSignature_MixU32(sig, (uint32_t)player->population_cap);
        sig = SimSignature_MixU32(sig, (uint32_t)(player->defeated ? 1u : 0u));
    }

    for (int i = 0; i < game->resource_count; ++i)
    {
        const ResourceNode *resource = &game->resources[i];
        sig = SimSignature_MixU32(sig, (uint32_t)(resource->active ? 1u : 0u));
        sig = SimSignature_MixU32(sig, (uint32_t)(resource->tx + 1024));
        sig = SimSignature_MixU32(sig, (uint32_t)(resource->ty + 1024));
        sig = SimSignature_MixU32(sig, (uint32_t)resource->amount);
        sig = SimSignature_MixU32(sig, (uint32_t)resource->type);
    }

    return sig;
}
