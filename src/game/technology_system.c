/*
    Technology system.

    What:
    - age-up validation/progress
    - research validation/progress
    - technology effect application

    How:
    - technologies are defined in a small static table (data-driven core)
    - each tech declares age requirement, prerequisite tech, cost, and effect payload
    - player-side `tech_available[]` flags are refreshed from current state
*/

#include "technology_system.h"
#include "constants.h"
#include <stddef.h>

typedef struct
{
    TechnologyType type;
    const char *name;
    PlayerAge min_age;
    TechnologyType prerequisite;
    ResourceStockpile cost;
    float research_time_seconds;
    int pop_cap_bonus;
    int gather_bonus_all_resources;
    int carry_capacity_bonus;
} TechnologyDefinition;

static const TechnologyDefinition TECHNOLOGY_DEFINITIONS[] = {
    {
        .type = TECHNOLOGY_LOGISTICS,
        .name = "Logistics",
        .min_age = PLAYER_AGE_2,
        .prerequisite = TECHNOLOGY_NONE,
        .cost = { .food = RESEARCH_LOGISTICS_FOOD_COST, .wood = RESEARCH_LOGISTICS_WOOD_COST, .stone = RESEARCH_LOGISTICS_STONE_COST, .gold = RESEARCH_LOGISTICS_GOLD_COST },
        .research_time_seconds = RESEARCH_LOGISTICS_TIME_SECONDS,
        .pop_cap_bonus = RESEARCH_LOGISTICS_POP_CAP_BONUS,
        .gather_bonus_all_resources = 0,
        .carry_capacity_bonus = 0
    },
    {
        .type = TECHNOLOGY_HAND_CART,
        .name = "Hand Cart",
        .min_age = PLAYER_AGE_3,
        .prerequisite = TECHNOLOGY_LOGISTICS,
        .cost = { .food = RESEARCH_HAND_CART_FOOD_COST, .wood = RESEARCH_HAND_CART_WOOD_COST, .stone = RESEARCH_HAND_CART_STONE_COST, .gold = RESEARCH_HAND_CART_GOLD_COST },
        .research_time_seconds = RESEARCH_HAND_CART_TIME_SECONDS,
        .pop_cap_bonus = 0,
        .gather_bonus_all_resources = RESEARCH_HAND_CART_GATHER_BONUS,
        .carry_capacity_bonus = 0
    },
    {
        .type = TECHNOLOGY_PACK_FRAMES,
        .name = "Pack Frames",
        .min_age = PLAYER_AGE_3,
        .prerequisite = TECHNOLOGY_HAND_CART,
        .cost = { .food = RESEARCH_PACK_FRAMES_FOOD_COST, .wood = RESEARCH_PACK_FRAMES_WOOD_COST, .stone = RESEARCH_PACK_FRAMES_STONE_COST, .gold = RESEARCH_PACK_FRAMES_GOLD_COST },
        .research_time_seconds = RESEARCH_PACK_FRAMES_TIME_SECONDS,
        .pop_cap_bonus = 0,
        .gather_bonus_all_resources = 0,
        .carry_capacity_bonus = RESEARCH_PACK_FRAMES_CARRY_BONUS
    }
};

typedef struct
{
    UnitType type;
    PlayerAge min_age;
    TechnologyType prerequisite;
} UnitUnlockDefinition;

static const UnitUnlockDefinition UNIT_UNLOCK_DEFINITIONS[] = {
    { .type = UNIT_TYPE_VILLAGER, .min_age = PLAYER_AGE_1, .prerequisite = TECHNOLOGY_NONE }
};

static int Technology_CountCompletedBuildings(const GameState *game, int player_id, BuildingType type);
static ResourceStockpile Technology_AgeUpCostForAge(PlayerAge current_age);
static const TechnologyDefinition *Technology_FindDefinition(TechnologyType tech);
static void Technology_ApplyResearchEffect(GameState *game, int player_id, const TechnologyDefinition *definition);
static void Technology_RefreshAvailability(GameState *game, int player_id);
static const UnitUnlockDefinition *Technology_FindUnitUnlockDefinition(UnitType type);

void TechnologySystem_HandleAgeUpRequest(GameState *game)
{
    if (!game)
    {
        return;
    }

    int player_id = game->input.age_up_player_id;
    ResourceStockpile cost = (ResourceStockpile){0};
    if (!TechnologySystem_QueryAgeUp(game, player_id, &cost, NULL))
    {
        return;
    }

    PlayerState *player = &game->players[player_id];
    GameState_SpendResources(game, player_id, &cost);
    player->age_up_in_progress = true;
    player->age_up_progress_seconds = 0.0f;
    player->age_up_total_seconds = AGE_UP_TIME_SECONDS;
}

void TechnologySystem_Update(GameState *game, float dt)
{
    if (!game)
    {
        return;
    }

    for (int i = 0; i < game->player_count; ++i)
    {
        PlayerState *player = &game->players[i];
        if (!player->active || !player->age_up_in_progress)
        {
            continue;
        }

        player->age_up_progress_seconds += dt;
        if (player->age_up_progress_seconds < player->age_up_total_seconds)
        {
            continue;
        }

        player->age_up_in_progress = false;
        player->age_up_progress_seconds = 0.0f;
        player->age_up_total_seconds = 0.0f;
        if (player->age < PLAYER_AGE_4)
        {
            player->age = (PlayerAge)((int)player->age + 1);
        }
    }

    for (int i = 0; i < game->player_count; ++i)
    {
        PlayerState *player = &game->players[i];
        if (!player->active || !player->research_in_progress || player->active_research == TECHNOLOGY_NONE)
        {
            continue;
        }

        player->research_progress_seconds += dt;
        if (player->research_progress_seconds < player->research_total_seconds)
        {
            continue;
        }

        TechnologyType completed = player->active_research;
        player->research_in_progress = false;
        player->active_research = TECHNOLOGY_NONE;
        player->research_progress_seconds = 0.0f;
        player->research_total_seconds = 0.0f;

        const TechnologyDefinition *definition = Technology_FindDefinition(completed);
        if (definition && completed > TECHNOLOGY_NONE && completed < TECHNOLOGY_COUNT)
        {
            player->researched[completed] = true;
            Technology_ApplyResearchEffect(game, i, definition);
        }
    }

    for (int i = 0; i < game->player_count; ++i)
    {
        Technology_RefreshAvailability(game, i);
    }
}

bool TechnologySystem_QueryAgeUp(
    const GameState *game,
    int player_id,
    ResourceStockpile *out_cost,
    const char **out_reason
)
{
    static const char *REASON_OK = "Ready";
    static const char *REASON_INVALID = "Invalid player";
    static const char *REASON_DEFEATED = "Player inactive/defeated";
    static const char *REASON_IN_PROGRESS = "Age up in progress";
    static const char *REASON_MAX_AGE = "Max age reached";
    static const char *REASON_REQ_HOUSE = "Need at least 1 completed House";
    static const char *REASON_REQ_STORAGE = "Need completed Storage Pit";
    static const char *REASON_REQ_HOUSES2 = "Need at least 2 completed Houses";
    static const char *REASON_RESOURCES = "Missing resources";

    if (out_cost)
    {
        *out_cost = (ResourceStockpile){0};
    }
    if (out_reason)
    {
        *out_reason = REASON_OK;
    }

    if (!game || player_id < 0 || player_id >= game->player_count)
    {
        if (out_reason) *out_reason = REASON_INVALID;
        return false;
    }

    const PlayerState *player = &game->players[player_id];
    if (!player->active || player->defeated)
    {
        if (out_reason) *out_reason = REASON_DEFEATED;
        return false;
    }
    if (player->age_up_in_progress)
    {
        if (out_reason) *out_reason = REASON_IN_PROGRESS;
        return false;
    }
    if (player->age >= PLAYER_AGE_4)
    {
        if (out_reason) *out_reason = REASON_MAX_AGE;
        return false;
    }

    PlayerAge next_age = (PlayerAge)((int)player->age + 1);
    int completed_houses = Technology_CountCompletedBuildings(game, player_id, BUILDING_TYPE_HOUSE);
    if (next_age >= PLAYER_AGE_2 && completed_houses < 1)
    {
        if (out_reason) *out_reason = REASON_REQ_HOUSE;
        return false;
    }
    if (next_age >= PLAYER_AGE_3 &&
        !GameState_HasBuildingType(game, player_id, BUILDING_TYPE_STORAGE_PIT, true))
    {
        if (out_reason) *out_reason = REASON_REQ_STORAGE;
        return false;
    }
    if (next_age >= PLAYER_AGE_4 && completed_houses < 2)
    {
        if (out_reason) *out_reason = REASON_REQ_HOUSES2;
        return false;
    }

    ResourceStockpile cost = Technology_AgeUpCostForAge(player->age);
    if (out_cost)
    {
        *out_cost = cost;
    }
    if (!GameState_CanAfford(game, player_id, &cost))
    {
        if (out_reason) *out_reason = REASON_RESOURCES;
        return false;
    }

    return true;
}

bool TechnologySystem_QueryResearch(
    const GameState *game,
    int player_id,
    TechnologyType tech,
    ResourceStockpile *out_cost,
    const char **out_reason
)
{
    static const char *REASON_OK = "Ready";
    static const char *REASON_INVALID = "Invalid player/tech";
    static const char *REASON_DEFEATED = "Player inactive/defeated";
    static const char *REASON_IN_PROGRESS = "Research already in progress";
    static const char *REASON_ALREADY = "Already researched";
    static const char *REASON_LOCKED = "Locked by age/prerequisites";
    static const char *REASON_RESOURCES = "Missing resources";

    if (out_cost)
    {
        *out_cost = (ResourceStockpile){0};
    }
    if (out_reason)
    {
        *out_reason = REASON_OK;
    }

    if (!game || player_id < 0 || player_id >= game->player_count ||
        tech <= TECHNOLOGY_NONE || tech >= TECHNOLOGY_COUNT)
    {
        if (out_reason) *out_reason = REASON_INVALID;
        return false;
    }

    const TechnologyDefinition *definition = Technology_FindDefinition(tech);
    if (!definition)
    {
        if (out_reason) *out_reason = REASON_INVALID;
        return false;
    }

    const PlayerState *player = &game->players[player_id];
    if (!player->active || player->defeated)
    {
        if (out_reason) *out_reason = REASON_DEFEATED;
        return false;
    }
    if (player->research_in_progress)
    {
        if (out_reason) *out_reason = REASON_IN_PROGRESS;
        return false;
    }
    if (player->researched[tech])
    {
        if (out_reason) *out_reason = REASON_ALREADY;
        return false;
    }
    if (player->age < definition->min_age ||
        (definition->prerequisite != TECHNOLOGY_NONE && !player->researched[definition->prerequisite]))
    {
        if (out_reason) *out_reason = REASON_LOCKED;
        return false;
    }

    if (out_cost)
    {
        *out_cost = definition->cost;
    }
    if (!GameState_CanAfford(game, player_id, &definition->cost))
    {
        if (out_reason) *out_reason = REASON_RESOURCES;
        return false;
    }

    return true;
}

bool TechnologySystem_IsBuildingUnlocked(
    const GameState *game,
    int player_id,
    BuildingType type,
    const char **out_reason
)
{
    static const char *REASON_OK = "Unlocked";
    static const char *REASON_INVALID = "Invalid player/building";
    static const char *REASON_AGE = "Locked by age";
    static const char *REASON_PREREQ = "Missing prerequisite building";

    if (out_reason)
    {
        *out_reason = REASON_OK;
    }

    if (!game || player_id < 0 || player_id >= game->player_count)
    {
        if (out_reason) *out_reason = REASON_INVALID;
        return false;
    }

    const BuildingBlueprint *blueprint = Building_GetBlueprint(type);
    if (!blueprint)
    {
        if (out_reason) *out_reason = REASON_INVALID;
        return false;
    }

    const PlayerState *player = &game->players[player_id];
    if ((int)player->age < blueprint->min_age)
    {
        if (out_reason) *out_reason = REASON_AGE;
        return false;
    }

    if (blueprint->prerequisite_type != BUILDING_PREREQ_NONE &&
        !GameState_HasBuildingType(game, player_id, (BuildingType)blueprint->prerequisite_type, true))
    {
        if (out_reason) *out_reason = REASON_PREREQ;
        return false;
    }

    return true;
}

bool TechnologySystem_IsUnitUnlocked(
    const GameState *game,
    int player_id,
    UnitType type,
    const char **out_reason
)
{
    static const char *REASON_OK = "Unlocked";
    static const char *REASON_INVALID = "Invalid player/unit";
    static const char *REASON_AGE = "Locked by age";
    static const char *REASON_TECH = "Missing prerequisite tech";

    if (out_reason)
    {
        *out_reason = REASON_OK;
    }

    if (!game || player_id < 0 || player_id >= game->player_count)
    {
        if (out_reason) *out_reason = REASON_INVALID;
        return false;
    }

    const UnitUnlockDefinition *definition = Technology_FindUnitUnlockDefinition(type);
    if (!definition)
    {
        if (out_reason) *out_reason = REASON_INVALID;
        return false;
    }

    const PlayerState *player = &game->players[player_id];
    if ((int)player->age < (int)definition->min_age)
    {
        if (out_reason) *out_reason = REASON_AGE;
        return false;
    }
    if (definition->prerequisite != TECHNOLOGY_NONE && !player->researched[definition->prerequisite])
    {
        if (out_reason) *out_reason = REASON_TECH;
        return false;
    }

    return true;
}

void TechnologySystem_HandleResearchRequest(GameState *game)
{
    if (!game)
    {
        return;
    }

    int player_id = game->input.research_player_id;
    TechnologyType tech = game->input.research_type;
    ResourceStockpile cost = (ResourceStockpile){0};
    if (!TechnologySystem_QueryResearch(game, player_id, tech, &cost, NULL))
    {
        return;
    }

    const TechnologyDefinition *definition = Technology_FindDefinition(tech);
    if (!definition)
    {
        return;
    }

    PlayerState *player = &game->players[player_id];
    GameState_SpendResources(game, player_id, &cost);
    player->research_in_progress = true;
    player->active_research = tech;
    player->research_progress_seconds = 0.0f;
    player->research_total_seconds = definition->research_time_seconds;
}

static int Technology_CountCompletedBuildings(const GameState *game, int player_id, BuildingType type)
{
    int count = 0;
    for (int i = 0; i < game->building_count; ++i)
    {
        const Building *building = &game->buildings[i];
        if (!building->active || building->owner_id != player_id || building->under_construction)
        {
            continue;
        }
        if (building->type == type)
        {
            count++;
        }
    }
    return count;
}

static ResourceStockpile Technology_AgeUpCostForAge(PlayerAge current_age)
{
    switch (current_age)
    {
        case PLAYER_AGE_1:
            return (ResourceStockpile){ .food = AGE2_UP_FOOD_COST, .wood = AGE2_UP_WOOD_COST, .stone = AGE2_UP_STONE_COST, .gold = AGE2_UP_GOLD_COST };
        case PLAYER_AGE_2:
            return (ResourceStockpile){ .food = AGE3_UP_FOOD_COST, .wood = AGE3_UP_WOOD_COST, .stone = AGE3_UP_STONE_COST, .gold = AGE3_UP_GOLD_COST };
        case PLAYER_AGE_3:
            return (ResourceStockpile){ .food = AGE4_UP_FOOD_COST, .wood = AGE4_UP_WOOD_COST, .stone = AGE4_UP_STONE_COST, .gold = AGE4_UP_GOLD_COST };
        case PLAYER_AGE_4:
        default:
            return (ResourceStockpile){0};
    }
}

static const TechnologyDefinition *Technology_FindDefinition(TechnologyType tech)
{
    for (size_t i = 0; i < sizeof(TECHNOLOGY_DEFINITIONS) / sizeof(TECHNOLOGY_DEFINITIONS[0]); ++i)
    {
        if (TECHNOLOGY_DEFINITIONS[i].type == tech)
        {
            return &TECHNOLOGY_DEFINITIONS[i];
        }
    }
    return NULL;
}

static void Technology_ApplyResearchEffect(GameState *game, int player_id, const TechnologyDefinition *definition)
{
    if (!game || !definition || player_id < 0 || player_id >= game->player_count)
    {
        return;
    }

    PlayerState *player = &game->players[player_id];
    player->population_cap_bonus_tech += definition->pop_cap_bonus;
    player->carry_capacity_bonus_tech += definition->carry_capacity_bonus;

    if (definition->gather_bonus_all_resources != 0)
    {
        for (int type = RESOURCE_TYPE_FOOD; type < RESOURCE_TYPE_COUNT; ++type)
        {
            player->gather_bonus_per_cycle[type] += definition->gather_bonus_all_resources;
        }
    }

    if (definition->carry_capacity_bonus != 0)
    {
        for (int i = 0; i < game->unit_count; ++i)
        {
            Unit *unit = &game->units[i];
            if (!unit->active || unit->owner_id != player_id)
            {
                continue;
            }

            unit->carry_capacity = game->economy.unit_carry_capacity + player->carry_capacity_bonus_tech;
        }
    }
}

static void Technology_RefreshAvailability(GameState *game, int player_id)
{
    if (!game || player_id < 0 || player_id >= game->player_count)
    {
        return;
    }

    PlayerState *player = &game->players[player_id];
    for (int tech = 0; tech < TECHNOLOGY_COUNT; ++tech)
    {
        player->tech_available[tech] = false;
    }

    if (!player->active || player->defeated)
    {
        return;
    }

    for (size_t i = 0; i < sizeof(TECHNOLOGY_DEFINITIONS) / sizeof(TECHNOLOGY_DEFINITIONS[0]); ++i)
    {
        const TechnologyDefinition *definition = &TECHNOLOGY_DEFINITIONS[i];
        TechnologyType tech = definition->type;
        if (player->researched[tech])
        {
            continue;
        }
        if (player->age < definition->min_age)
        {
            continue;
        }
        if (definition->prerequisite != TECHNOLOGY_NONE &&
            !player->researched[definition->prerequisite])
        {
            continue;
        }
        player->tech_available[tech] = true;
    }
}

static const UnitUnlockDefinition *Technology_FindUnitUnlockDefinition(UnitType type)
{
    for (size_t i = 0; i < sizeof(UNIT_UNLOCK_DEFINITIONS) / sizeof(UNIT_UNLOCK_DEFINITIONS[0]); ++i)
    {
        if (UNIT_UNLOCK_DEFINITIONS[i].type == type)
        {
            return &UNIT_UNLOCK_DEFINITIONS[i];
        }
    }
    return NULL;
}
