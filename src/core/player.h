#ifndef PLAYER_H
#define PLAYER_H

#include <stdbool.h>
#include "resource.h"

typedef enum
{
    TECHNOLOGY_NONE = 0,
    TECHNOLOGY_LOGISTICS,
    TECHNOLOGY_HAND_CART,
    TECHNOLOGY_PACK_FRAMES,
    TECHNOLOGY_COUNT
} TechnologyType;

typedef enum
{
    PLAYER_AGE_1 = 1,
    PLAYER_AGE_2 = 2,
    PLAYER_AGE_3 = 3,
    PLAYER_AGE_4 = 4
} PlayerAge;

typedef struct
{
    int id;
    bool active;
    bool defeated;
    ResourceStockpile stockpile;
    int population_used;
    int population_cap;
    int population_cap_bonus_tech;
    int carry_capacity_bonus_tech;
    int gather_bonus_per_cycle[RESOURCE_TYPE_COUNT];
    PlayerAge age;
    bool age_up_in_progress;
    float age_up_progress_seconds;
    float age_up_total_seconds;
    bool tech_available[TECHNOLOGY_COUNT];
    bool researched[TECHNOLOGY_COUNT];
    bool research_in_progress;
    TechnologyType active_research;
    float research_progress_seconds;
    float research_total_seconds;
} PlayerState;

void Player_Init(PlayerState *player, int id, int starting_pop_cap);

#endif
