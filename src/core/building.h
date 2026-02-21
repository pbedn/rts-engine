#ifndef BUILDING_H
#define BUILDING_H

#include <stdbool.h>
#include "resource.h"
#include "unit.h"

#define BUILDING_PREREQ_NONE (-1)
#define BUILDING_TRAIN_QUEUE_MAX 8

typedef enum
{
    BUILDING_TYPE_TOWN_CENTER = 0,
    BUILDING_TYPE_HOUSE,
    BUILDING_TYPE_STORAGE_PIT,
    BUILDING_TYPE_COUNT
} BuildingType;

typedef struct
{
    BuildingType type;
    int width;
    int height;
    int min_age;
    int pop_cap_bonus;
    float build_time_seconds;
    ResourceStockpile cost;
    int prerequisite_type;
} BuildingBlueprint;

typedef struct
{
    int id;
    bool active;
    int owner_id;
    int tx;
    int ty;
    int width;
    int height;
    int pop_cap_bonus;
    BuildingType type;
    bool under_construction;
    float build_progress_seconds;
    float build_time_seconds;
    int builder_unit_id;
    bool has_rally_point;
    int rally_tx;
    int rally_ty;
    UnitType training_queue[BUILDING_TRAIN_QUEUE_MAX];
    int training_queue_count;
    float training_progress_seconds;
} Building;

void Building_Init(
    Building *building,
    int id,
    int owner_id,
    int tx,
    int ty,
    int width,
    int height,
    int pop_cap_bonus,
    BuildingType type,
    bool under_construction,
    float build_time_seconds,
    int builder_unit_id
);
const BuildingBlueprint *Building_GetBlueprint(BuildingType type);
const char *Building_TypeName(BuildingType type);
const char *Building_TypePurpose(BuildingType type);

#endif
