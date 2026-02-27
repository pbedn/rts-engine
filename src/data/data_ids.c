/*
    Stable ID parsing for data files.

    IDs are lowercase snake_case strings to keep CSV/TOML references explicit
    and easy to diff.
*/

#include "data_ids.h"

#include <string.h>

bool Data_ParseUnitType(const char *text, UnitType *out_type)
{
    if (!text || !out_type)
    {
        return false;
    }

    if (strcmp(text, "villager") == 0)
    {
        *out_type = UNIT_TYPE_VILLAGER;
        return true;
    }

    return false;
}

bool Data_ParseBuildingType(const char *text, BuildingType *out_type)
{
    if (!text || !out_type)
    {
        return false;
    }

    if (strcmp(text, "town_center") == 0)
    {
        *out_type = BUILDING_TYPE_TOWN_CENTER;
        return true;
    }
    if (strcmp(text, "house") == 0)
    {
        *out_type = BUILDING_TYPE_HOUSE;
        return true;
    }
    if (strcmp(text, "storage_pit") == 0)
    {
        *out_type = BUILDING_TYPE_STORAGE_PIT;
        return true;
    }

    return false;
}

bool Data_ParseTechnologyType(const char *text, TechnologyType *out_type)
{
    if (!text || !out_type)
    {
        return false;
    }

    if (strcmp(text, "none") == 0)
    {
        *out_type = TECHNOLOGY_NONE;
        return true;
    }
    if (strcmp(text, "logistics") == 0)
    {
        *out_type = TECHNOLOGY_LOGISTICS;
        return true;
    }
    if (strcmp(text, "hand_cart") == 0)
    {
        *out_type = TECHNOLOGY_HAND_CART;
        return true;
    }
    if (strcmp(text, "pack_frames") == 0)
    {
        *out_type = TECHNOLOGY_PACK_FRAMES;
        return true;
    }

    return false;
}
