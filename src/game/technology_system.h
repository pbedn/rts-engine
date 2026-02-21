#ifndef TECHNOLOGY_SYSTEM_H
#define TECHNOLOGY_SYSTEM_H

#include "../core/gamestate.h"

// Handles age-up requests and progress updates.
bool TechnologySystem_QueryAgeUp(
    const GameState *game,
    int player_id,
    ResourceStockpile *out_cost,
    const char **out_reason
);
bool TechnologySystem_QueryResearch(
    const GameState *game,
    int player_id,
    TechnologyType tech,
    ResourceStockpile *out_cost,
    const char **out_reason
);
bool TechnologySystem_IsBuildingUnlocked(
    const GameState *game,
    int player_id,
    BuildingType type,
    const char **out_reason
);
bool TechnologySystem_IsUnitUnlocked(
    const GameState *game,
    int player_id,
    UnitType type,
    const char **out_reason
);
void TechnologySystem_HandleAgeUpRequest(GameState *game);
void TechnologySystem_HandleResearchRequest(GameState *game);
void TechnologySystem_Update(GameState *game, float dt);

#endif
