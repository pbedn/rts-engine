/*
    Data catalog semantic checks.

    These checks run after parsing to catch cross-reference and range errors
    early, before simulation starts.
*/

#include "data_validation.h"

#include <stdarg.h>
#include <stdio.h>

static void DataValidation_SetError(char *error, int error_cap, const char *fmt, ...);

bool DataValidation_ValidateCatalog(const DataCatalog *catalog, char *error, int error_cap)
{
    if (!catalog)
    {
        DataValidation_SetError(error, error_cap, "catalog: null");
        return false;
    }

    for (int i = 0; i < UNIT_TYPE_COUNT; ++i)
    {
        if (!catalog->has_unit[i])
        {
            DataValidation_SetError(error, error_cap, "units: missing row for type=%d", i);
            return false;
        }
        const UnitTemplate *unit = &catalog->units[i];
        if (!unit->name || unit->name[0] == '\0')
        {
            DataValidation_SetError(error, error_cap, "units: type=%d missing name", i);
            return false;
        }
        if (unit->population_cost <= 0 || unit->max_health <= 0 || unit->attack_range_tiles <= 0 ||
            unit->attack_cooldown_seconds <= 0.0f || unit->train_time_seconds <= 0.0f)
        {
            DataValidation_SetError(error, error_cap, "units: type=%d invalid non-positive numeric value", i);
            return false;
        }
    }

    for (int i = 0; i < BUILDING_TYPE_COUNT; ++i)
    {
        if (!catalog->has_building[i])
        {
            DataValidation_SetError(error, error_cap, "buildings: missing row for type=%d", i);
            return false;
        }
        const BuildingBlueprint *building = &catalog->buildings[i];
        if (building->width <= 0 || building->height <= 0 || building->build_time_seconds <= 0.0f)
        {
            DataValidation_SetError(error, error_cap, "buildings: type=%d invalid dimensions/time", i);
            return false;
        }
        if (building->min_age < PLAYER_AGE_1 || building->min_age > PLAYER_AGE_4)
        {
            DataValidation_SetError(error, error_cap, "buildings: type=%d invalid min_age", i);
            return false;
        }
        if (building->prerequisite_type >= BUILDING_TYPE_COUNT)
        {
            DataValidation_SetError(error, error_cap, "buildings: type=%d invalid prerequisite", i);
            return false;
        }
    }

    for (int i = 1; i < TECHNOLOGY_COUNT; ++i)
    {
        if (!catalog->has_technology[i])
        {
            DataValidation_SetError(error, error_cap, "technologies: missing row for type=%d", i);
            return false;
        }
        const TechnologyData *tech = &catalog->technologies[i];
        if (tech->name[0] == '\0' || tech->research_time_seconds <= 0.0f)
        {
            DataValidation_SetError(error, error_cap, "technologies: type=%d invalid name/time", i);
            return false;
        }
        if (tech->min_age < PLAYER_AGE_1 || tech->min_age > PLAYER_AGE_4)
        {
            DataValidation_SetError(error, error_cap, "technologies: type=%d invalid min_age", i);
            return false;
        }
        if (tech->prerequisite == tech->type)
        {
            DataValidation_SetError(error, error_cap, "technologies: type=%d self prerequisite", i);
            return false;
        }
        if (tech->prerequisite > TECHNOLOGY_NONE && !catalog->has_technology[tech->prerequisite])
        {
            DataValidation_SetError(error, error_cap, "technologies: type=%d missing prerequisite row", i);
            return false;
        }
    }

    if (!catalog->has_rules)
    {
        DataValidation_SetError(error, error_cap, "rules: missing");
        return false;
    }
    if (catalog->rules.fixed_dt_seconds <= 0.0f || catalog->rules.max_frame_seconds <= 0.0f ||
        catalog->rules.max_steps_per_frame <= 0)
    {
        DataValidation_SetError(error, error_cap, "rules: invalid simulation timing values");
        return false;
    }
    if (catalog->rules.unit_carry_capacity <= 0 || catalog->rules.ai_aggro_range_tiles <= 0 ||
        catalog->rules.age_up_time_seconds <= 0.0f)
    {
        DataValidation_SetError(error, error_cap, "rules: invalid economy/ai/age_up values");
        return false;
    }

    return true;
}

static void DataValidation_SetError(char *error, int error_cap, const char *fmt, ...)
{
    if (!error || error_cap <= 0)
    {
        return;
    }

    va_list args;
    va_start(args, fmt);
    vsnprintf(error, (size_t)error_cap, fmt, args);
    va_end(args);
}
