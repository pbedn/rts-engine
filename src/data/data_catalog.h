#ifndef DATA_CATALOG_H
#define DATA_CATALOG_H

#include <stdbool.h>

#include "../core/unit.h"
#include "../core/building.h"
#include "../core/player.h"
#include "../core/resource.h"

/*
    Runtime gameplay definitions loaded from flat files.

    This module owns file-backed data for balance values so tuning does not
    require recompiling game logic.
*/

typedef struct
{
    TechnologyType type;
    char name[32];
    PlayerAge min_age;
    TechnologyType prerequisite;
    ResourceStockpile cost;
    float research_time_seconds;
    int pop_cap_bonus;
    int gather_bonus_all_resources;
    int carry_capacity_bonus;
} TechnologyData;

typedef struct
{
    float fixed_dt_seconds;
    float max_frame_seconds;
    int max_steps_per_frame;

    int unit_carry_capacity;
    int gather_per_cycle[RESOURCE_TYPE_COUNT];

    int ai_aggro_range_tiles;

    float age_up_time_seconds;
    ResourceStockpile age_up_cost_by_age[5];
} GameRulesData;

typedef struct
{
    UnitTemplate units[UNIT_TYPE_COUNT];
    bool has_unit[UNIT_TYPE_COUNT];

    BuildingBlueprint buildings[BUILDING_TYPE_COUNT];
    bool has_building[BUILDING_TYPE_COUNT];

    TechnologyData technologies[TECHNOLOGY_COUNT];
    bool has_technology[TECHNOLOGY_COUNT];

    GameRulesData rules;
    bool has_rules;
} DataCatalog;

void DataCatalog_Reset(DataCatalog *catalog);

#endif
