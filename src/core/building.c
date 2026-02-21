#include <stddef.h>
#include "building.h"

static const BuildingBlueprint BUILDING_BLUEPRINTS[BUILDING_TYPE_COUNT] = {
    {
        .type = BUILDING_TYPE_TOWN_CENTER,
        .width = 2,
        .height = 2,
        .pop_cap_bonus = 5,
        .build_time_seconds = 10.0f,
        .cost = { .food = 0, .wood = 0, .stone = 0, .gold = 0 },
        .prerequisite_type = BUILDING_PREREQ_NONE
    },
    {
        .type = BUILDING_TYPE_HOUSE,
        .width = 2,
        .height = 2,
        .pop_cap_bonus = 5,
        .build_time_seconds = 4.0f,
        .cost = { .food = 0, .wood = 35, .stone = 0, .gold = 0 },
        .prerequisite_type = BUILDING_TYPE_TOWN_CENTER
    },
    {
        .type = BUILDING_TYPE_STORAGE_PIT,
        .width = 2,
        .height = 2,
        .pop_cap_bonus = 0,
        .build_time_seconds = 5.0f,
        .cost = { .food = 0, .wood = 55, .stone = 0, .gold = 0 },
        .prerequisite_type = BUILDING_TYPE_TOWN_CENTER
    }
};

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
)
{
    building->id = id;
    building->active = true;
    building->owner_id = owner_id;
    building->tx = tx;
    building->ty = ty;
    building->width = width;
    building->height = height;
    building->pop_cap_bonus = pop_cap_bonus;
    building->type = type;
    building->under_construction = under_construction;
    building->build_progress_seconds = 0.0f;
    building->build_time_seconds = build_time_seconds;
    building->builder_unit_id = builder_unit_id;
    building->has_rally_point = false;
    building->rally_tx = tx;
    building->rally_ty = ty;
    for (int i = 0; i < BUILDING_TRAIN_QUEUE_MAX; ++i)
    {
        building->training_queue[i] = UNIT_TYPE_VILLAGER;
    }
    building->training_queue_count = 0;
    building->training_progress_seconds = 0.0f;
}

const BuildingBlueprint *Building_GetBlueprint(BuildingType type)
{
    if (type < 0 || type >= BUILDING_TYPE_COUNT)
    {
        return NULL;
    }

    return &BUILDING_BLUEPRINTS[type];
}
