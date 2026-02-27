/*
    CSV parsing for gameplay definition tables.

    Parsing is intentionally strict and small:
    - exact header match
    - fixed column count
    - explicit enum ID parsing
    - fail-fast with file/line diagnostics
*/

#include "data_csv_loader.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "data_ids.h"

#define DATA_CSV_LINE_CAP 512
#define DATA_CSV_MAX_COLUMNS 24

static void DataCsv_SetError(char *error, int error_cap, const char *fmt, ...);
static char *DataCsv_Trim(char *text);
static int DataCsv_SplitColumns(char *line, char *columns[], int max_columns);
static bool DataCsv_ParseInt(const char *text, int *out_value);
static bool DataCsv_ParseFloat(const char *text, float *out_value);

bool DataCsv_LoadUnits(const char *path, DataCatalog *catalog, char *error, int error_cap)
{
    const char *expected_header = "id,name,population_cost,max_health,attack_damage,attack_range_tiles,attack_cooldown_seconds,train_time_seconds,cost_food,cost_wood,cost_stone,cost_gold";

    if (!path || !catalog)
    {
        DataCsv_SetError(error, error_cap, "units: invalid argument");
        return false;
    }

    FILE *file = fopen(path, "r");
    if (!file)
    {
        DataCsv_SetError(error, error_cap, "units: cannot open %s", path);
        return false;
    }

    char line[DATA_CSV_LINE_CAP];
    int line_no = 0;
    bool header_read = false;
    int loaded_count = 0;

    while (fgets(line, (int)sizeof(line), file))
    {
        line_no++;
        char *trimmed = DataCsv_Trim(line);
        if (trimmed[0] == '\0' || trimmed[0] == '#')
        {
            continue;
        }

        if (!header_read)
        {
            if (strcmp(trimmed, expected_header) != 0)
            {
                fclose(file);
                DataCsv_SetError(error, error_cap, "units:%d invalid header", line_no);
                return false;
            }
            header_read = true;
            continue;
        }

        char *columns[DATA_CSV_MAX_COLUMNS] = {0};
        int column_count = DataCsv_SplitColumns(trimmed, columns, DATA_CSV_MAX_COLUMNS);
        if (column_count != 12)
        {
            fclose(file);
            DataCsv_SetError(error, error_cap, "units:%d expected 12 columns, got %d", line_no, column_count);
            return false;
        }

        UnitType type = UNIT_TYPE_COUNT;
        if (!Data_ParseUnitType(columns[0], &type))
        {
            fclose(file);
            DataCsv_SetError(error, error_cap, "units:%d unknown unit id '%s'", line_no, columns[0]);
            return false;
        }

        if (catalog->has_unit[type])
        {
            fclose(file);
            DataCsv_SetError(error, error_cap, "units:%d duplicate unit id '%s'", line_no, columns[0]);
            return false;
        }

        UnitTemplate row = {0};
        row.type = type;
        row.name = NULL;

        if (!DataCsv_ParseInt(columns[2], &row.population_cost) ||
            !DataCsv_ParseInt(columns[3], &row.max_health) ||
            !DataCsv_ParseInt(columns[4], &row.attack_damage) ||
            !DataCsv_ParseInt(columns[5], &row.attack_range_tiles) ||
            !DataCsv_ParseFloat(columns[6], &row.attack_cooldown_seconds) ||
            !DataCsv_ParseFloat(columns[7], &row.train_time_seconds) ||
            !DataCsv_ParseInt(columns[8], &row.train_cost.food) ||
            !DataCsv_ParseInt(columns[9], &row.train_cost.wood) ||
            !DataCsv_ParseInt(columns[10], &row.train_cost.stone) ||
            !DataCsv_ParseInt(columns[11], &row.train_cost.gold))
        {
            fclose(file);
            DataCsv_SetError(error, error_cap, "units:%d invalid numeric field", line_no);
            return false;
        }

        // Keep name storage static to avoid heap usage in deterministic data path.
        static char unit_names[UNIT_TYPE_COUNT][32];
        snprintf(unit_names[type], sizeof(unit_names[type]), "%s", columns[1]);
        row.name = unit_names[type];

        catalog->units[type] = row;
        catalog->has_unit[type] = true;
        loaded_count++;
    }

    fclose(file);

    if (!header_read)
    {
        DataCsv_SetError(error, error_cap, "units: missing header");
        return false;
    }

    if (loaded_count != UNIT_TYPE_COUNT)
    {
        DataCsv_SetError(error, error_cap, "units: expected %d rows, got %d", UNIT_TYPE_COUNT, loaded_count);
        return false;
    }

    return true;
}

bool DataCsv_LoadBuildings(const char *path, DataCatalog *catalog, char *error, int error_cap)
{
    const char *expected_header = "id,name,width,height,min_age,pop_cap_bonus,build_time_seconds,cost_food,cost_wood,cost_stone,cost_gold,prerequisite";

    if (!path || !catalog)
    {
        DataCsv_SetError(error, error_cap, "buildings: invalid argument");
        return false;
    }

    FILE *file = fopen(path, "r");
    if (!file)
    {
        DataCsv_SetError(error, error_cap, "buildings: cannot open %s", path);
        return false;
    }

    char line[DATA_CSV_LINE_CAP];
    int line_no = 0;
    bool header_read = false;
    int loaded_count = 0;

    while (fgets(line, (int)sizeof(line), file))
    {
        line_no++;
        char *trimmed = DataCsv_Trim(line);
        if (trimmed[0] == '\0' || trimmed[0] == '#')
        {
            continue;
        }

        if (!header_read)
        {
            if (strcmp(trimmed, expected_header) != 0)
            {
                fclose(file);
                DataCsv_SetError(error, error_cap, "buildings:%d invalid header", line_no);
                return false;
            }
            header_read = true;
            continue;
        }

        char *columns[DATA_CSV_MAX_COLUMNS] = {0};
        int column_count = DataCsv_SplitColumns(trimmed, columns, DATA_CSV_MAX_COLUMNS);
        if (column_count != 12)
        {
            fclose(file);
            DataCsv_SetError(error, error_cap, "buildings:%d expected 12 columns, got %d", line_no, column_count);
            return false;
        }

        BuildingType type = BUILDING_TYPE_COUNT;
        if (!Data_ParseBuildingType(columns[0], &type))
        {
            fclose(file);
            DataCsv_SetError(error, error_cap, "buildings:%d unknown building id '%s'", line_no, columns[0]);
            return false;
        }

        if (catalog->has_building[type])
        {
            fclose(file);
            DataCsv_SetError(error, error_cap, "buildings:%d duplicate building id '%s'", line_no, columns[0]);
            return false;
        }

        BuildingBlueprint row = {0};
        row.type = type;

        if (!DataCsv_ParseInt(columns[2], &row.width) ||
            !DataCsv_ParseInt(columns[3], &row.height) ||
            !DataCsv_ParseInt(columns[4], &row.min_age) ||
            !DataCsv_ParseInt(columns[5], &row.pop_cap_bonus) ||
            !DataCsv_ParseFloat(columns[6], &row.build_time_seconds) ||
            !DataCsv_ParseInt(columns[7], &row.cost.food) ||
            !DataCsv_ParseInt(columns[8], &row.cost.wood) ||
            !DataCsv_ParseInt(columns[9], &row.cost.stone) ||
            !DataCsv_ParseInt(columns[10], &row.cost.gold))
        {
            fclose(file);
            DataCsv_SetError(error, error_cap, "buildings:%d invalid numeric field", line_no);
            return false;
        }

        if (strcmp(columns[11], "none") == 0)
        {
            row.prerequisite_type = BUILDING_PREREQ_NONE;
        }
        else
        {
            BuildingType prereq_type = BUILDING_TYPE_COUNT;
            if (!Data_ParseBuildingType(columns[11], &prereq_type))
            {
                fclose(file);
                DataCsv_SetError(error, error_cap, "buildings:%d unknown prerequisite '%s'", line_no, columns[11]);
                return false;
            }
            row.prerequisite_type = prereq_type;
        }

        catalog->buildings[type] = row;
        catalog->has_building[type] = true;
        loaded_count++;
    }

    fclose(file);

    if (!header_read)
    {
        DataCsv_SetError(error, error_cap, "buildings: missing header");
        return false;
    }

    if (loaded_count != BUILDING_TYPE_COUNT)
    {
        DataCsv_SetError(error, error_cap, "buildings: expected %d rows, got %d", BUILDING_TYPE_COUNT, loaded_count);
        return false;
    }

    return true;
}

bool DataCsv_LoadTechnologies(const char *path, DataCatalog *catalog, char *error, int error_cap)
{
    const char *expected_header = "id,name,min_age,prerequisite,cost_food,cost_wood,cost_stone,cost_gold,research_time_seconds,pop_cap_bonus,gather_bonus_all_resources,carry_capacity_bonus";

    if (!path || !catalog)
    {
        DataCsv_SetError(error, error_cap, "technologies: invalid argument");
        return false;
    }

    FILE *file = fopen(path, "r");
    if (!file)
    {
        DataCsv_SetError(error, error_cap, "technologies: cannot open %s", path);
        return false;
    }

    char line[DATA_CSV_LINE_CAP];
    int line_no = 0;
    bool header_read = false;
    int loaded_count = 0;

    while (fgets(line, (int)sizeof(line), file))
    {
        line_no++;
        char *trimmed = DataCsv_Trim(line);
        if (trimmed[0] == '\0' || trimmed[0] == '#')
        {
            continue;
        }

        if (!header_read)
        {
            if (strcmp(trimmed, expected_header) != 0)
            {
                fclose(file);
                DataCsv_SetError(error, error_cap, "technologies:%d invalid header", line_no);
                return false;
            }
            header_read = true;
            continue;
        }

        char *columns[DATA_CSV_MAX_COLUMNS] = {0};
        int column_count = DataCsv_SplitColumns(trimmed, columns, DATA_CSV_MAX_COLUMNS);
        if (column_count != 12)
        {
            fclose(file);
            DataCsv_SetError(error, error_cap, "technologies:%d expected 12 columns, got %d", line_no, column_count);
            return false;
        }

        TechnologyType type = TECHNOLOGY_NONE;
        if (!Data_ParseTechnologyType(columns[0], &type) || type == TECHNOLOGY_NONE)
        {
            fclose(file);
            DataCsv_SetError(error, error_cap, "technologies:%d unknown technology id '%s'", line_no, columns[0]);
            return false;
        }

        if (catalog->has_technology[type])
        {
            fclose(file);
            DataCsv_SetError(error, error_cap, "technologies:%d duplicate technology id '%s'", line_no, columns[0]);
            return false;
        }

        TechnologyData row = {0};
        row.type = type;
        if (!DataCsv_ParseInt(columns[2], (int *)&row.min_age) ||
            !DataCsv_ParseInt(columns[4], &row.cost.food) ||
            !DataCsv_ParseInt(columns[5], &row.cost.wood) ||
            !DataCsv_ParseInt(columns[6], &row.cost.stone) ||
            !DataCsv_ParseInt(columns[7], &row.cost.gold) ||
            !DataCsv_ParseFloat(columns[8], &row.research_time_seconds) ||
            !DataCsv_ParseInt(columns[9], &row.pop_cap_bonus) ||
            !DataCsv_ParseInt(columns[10], &row.gather_bonus_all_resources) ||
            !DataCsv_ParseInt(columns[11], &row.carry_capacity_bonus))
        {
            fclose(file);
            DataCsv_SetError(error, error_cap, "technologies:%d invalid numeric field", line_no);
            return false;
        }

        TechnologyType prerequisite = TECHNOLOGY_NONE;
        if (!Data_ParseTechnologyType(columns[3], &prerequisite))
        {
            fclose(file);
            DataCsv_SetError(error, error_cap, "technologies:%d unknown prerequisite '%s'", line_no, columns[3]);
            return false;
        }

        row.prerequisite = prerequisite;
        snprintf(row.name, sizeof(row.name), "%s", columns[1]);

        catalog->technologies[type] = row;
        catalog->has_technology[type] = true;
        loaded_count++;
    }

    fclose(file);

    if (!header_read)
    {
        DataCsv_SetError(error, error_cap, "technologies: missing header");
        return false;
    }

    if (loaded_count != (TECHNOLOGY_COUNT - 1))
    {
        DataCsv_SetError(error, error_cap, "technologies: expected %d rows, got %d", TECHNOLOGY_COUNT - 1, loaded_count);
        return false;
    }

    return true;
}

static void DataCsv_SetError(char *error, int error_cap, const char *fmt, ...)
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

static char *DataCsv_Trim(char *text)
{
    if (!text)
    {
        return text;
    }

    while (*text && isspace((unsigned char)*text))
    {
        text++;
    }

    size_t len = strlen(text);
    while (len > 0 && isspace((unsigned char)text[len - 1]))
    {
        text[len - 1] = '\0';
        len--;
    }

    return text;
}

static int DataCsv_SplitColumns(char *line, char *columns[], int max_columns)
{
    if (!line || !columns || max_columns <= 0)
    {
        return 0;
    }

    int count = 0;
    char *cursor = line;

    while (*cursor && count < max_columns)
    {
        columns[count++] = DataCsv_Trim(cursor);

        char *comma = strchr(cursor, ',');
        if (!comma)
        {
            break;
        }

        *comma = '\0';
        cursor = comma + 1;
    }

    for (int i = 0; i < count; ++i)
    {
        columns[i] = DataCsv_Trim(columns[i]);
    }

    return count;
}

static bool DataCsv_ParseInt(const char *text, int *out_value)
{
    if (!text || !out_value)
    {
        return false;
    }

    char *end = NULL;
    long value = strtol(text, &end, 10);
    if (end == text || *end != '\0')
    {
        return false;
    }

    *out_value = (int)value;
    return true;
}

static bool DataCsv_ParseFloat(const char *text, float *out_value)
{
    if (!text || !out_value)
    {
        return false;
    }

    char *end = NULL;
    float value = strtof(text, &end);
    if (end == text || *end != '\0')
    {
        return false;
    }

    *out_value = value;
    return true;
}
