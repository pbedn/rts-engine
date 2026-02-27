/*
    Minimal TOML loader for deterministic game rules.

    Scope is intentionally narrow:
    - section headers: [section]
    - scalar numeric key/value pairs
    - '#' comments and blank lines
*/

#include "data_toml_loader.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DATA_TOML_LINE_CAP 256

typedef enum
{
    TOML_SECTION_NONE = 0,
    TOML_SECTION_SIMULATION,
    TOML_SECTION_ECONOMY,
    TOML_SECTION_AI,
    TOML_SECTION_AGE_UP
} TomlSection;

typedef struct
{
    bool fixed_dt_seconds;
    bool max_frame_seconds;
    bool max_steps_per_frame;
    bool unit_carry_capacity;
    bool gather_food;
    bool gather_wood;
    bool gather_stone;
    bool gather_gold;
    bool ai_aggro_range_tiles;
    bool age_up_time_seconds;
    bool age2_food;
    bool age2_wood;
    bool age2_stone;
    bool age2_gold;
    bool age3_food;
    bool age3_wood;
    bool age3_stone;
    bool age3_gold;
    bool age4_food;
    bool age4_wood;
    bool age4_stone;
    bool age4_gold;
} GameRulesRequiredFlags;

static void DataToml_SetError(char *error, int error_cap, const char *fmt, ...);
static char *DataToml_Trim(char *text);
static bool DataToml_ParseInt(const char *text, int *out_value);
static bool DataToml_ParseFloat(const char *text, float *out_value);
static bool DataToml_ParseSection(const char *text, TomlSection *out_section);

bool DataToml_LoadGameRules(const char *path, DataCatalog *catalog, char *error, int error_cap)
{
    if (!path || !catalog)
    {
        DataToml_SetError(error, error_cap, "rules: invalid argument");
        return false;
    }

    FILE *file = fopen(path, "r");
    if (!file)
    {
        DataToml_SetError(error, error_cap, "rules: cannot open %s", path);
        return false;
    }

    GameRulesData rules = {0};
    rules.gather_per_cycle[RESOURCE_TYPE_NONE] = 0;

    GameRulesRequiredFlags required = {0};
    TomlSection section = TOML_SECTION_NONE;

    char line[DATA_TOML_LINE_CAP];
    int line_no = 0;
    while (fgets(line, (int)sizeof(line), file))
    {
        line_no++;
        char *trimmed = DataToml_Trim(line);
        if (trimmed[0] == '\0' || trimmed[0] == '#')
        {
            continue;
        }

        if (trimmed[0] == '[')
        {
            if (!DataToml_ParseSection(trimmed, &section))
            {
                fclose(file);
                DataToml_SetError(error, error_cap, "rules:%d invalid section", line_no);
                return false;
            }
            continue;
        }

        char *eq = strchr(trimmed, '=');
        if (!eq)
        {
            fclose(file);
            DataToml_SetError(error, error_cap, "rules:%d expected key=value", line_no);
            return false;
        }

        *eq = '\0';
        char *key = DataToml_Trim(trimmed);
        char *value = DataToml_Trim(eq + 1);

        if (section == TOML_SECTION_SIMULATION)
        {
            if (strcmp(key, "fixed_dt_seconds") == 0)
            {
                if (!DataToml_ParseFloat(value, &rules.fixed_dt_seconds))
                {
                    fclose(file);
                    DataToml_SetError(error, error_cap, "rules:%d invalid float", line_no);
                    return false;
                }
                required.fixed_dt_seconds = true;
            }
            else if (strcmp(key, "max_frame_seconds") == 0)
            {
                if (!DataToml_ParseFloat(value, &rules.max_frame_seconds))
                {
                    fclose(file);
                    DataToml_SetError(error, error_cap, "rules:%d invalid float", line_no);
                    return false;
                }
                required.max_frame_seconds = true;
            }
            else if (strcmp(key, "max_steps_per_frame") == 0)
            {
                if (!DataToml_ParseInt(value, &rules.max_steps_per_frame))
                {
                    fclose(file);
                    DataToml_SetError(error, error_cap, "rules:%d invalid int", line_no);
                    return false;
                }
                required.max_steps_per_frame = true;
            }
            else
            {
                fclose(file);
                DataToml_SetError(error, error_cap, "rules:%d unknown key '%s'", line_no, key);
                return false;
            }
        }
        else if (section == TOML_SECTION_ECONOMY)
        {
            if (strcmp(key, "unit_carry_capacity") == 0)
            {
                if (!DataToml_ParseInt(value, &rules.unit_carry_capacity))
                {
                    fclose(file);
                    DataToml_SetError(error, error_cap, "rules:%d invalid int", line_no);
                    return false;
                }
                required.unit_carry_capacity = true;
            }
            else if (strcmp(key, "gather_food") == 0)
            {
                if (!DataToml_ParseInt(value, &rules.gather_per_cycle[RESOURCE_TYPE_FOOD]))
                {
                    fclose(file);
                    DataToml_SetError(error, error_cap, "rules:%d invalid int", line_no);
                    return false;
                }
                required.gather_food = true;
            }
            else if (strcmp(key, "gather_wood") == 0)
            {
                if (!DataToml_ParseInt(value, &rules.gather_per_cycle[RESOURCE_TYPE_WOOD]))
                {
                    fclose(file);
                    DataToml_SetError(error, error_cap, "rules:%d invalid int", line_no);
                    return false;
                }
                required.gather_wood = true;
            }
            else if (strcmp(key, "gather_stone") == 0)
            {
                if (!DataToml_ParseInt(value, &rules.gather_per_cycle[RESOURCE_TYPE_STONE]))
                {
                    fclose(file);
                    DataToml_SetError(error, error_cap, "rules:%d invalid int", line_no);
                    return false;
                }
                required.gather_stone = true;
            }
            else if (strcmp(key, "gather_gold") == 0)
            {
                if (!DataToml_ParseInt(value, &rules.gather_per_cycle[RESOURCE_TYPE_GOLD]))
                {
                    fclose(file);
                    DataToml_SetError(error, error_cap, "rules:%d invalid int", line_no);
                    return false;
                }
                required.gather_gold = true;
            }
            else
            {
                fclose(file);
                DataToml_SetError(error, error_cap, "rules:%d unknown key '%s'", line_no, key);
                return false;
            }
        }
        else if (section == TOML_SECTION_AI)
        {
            if (strcmp(key, "aggro_range_tiles") == 0)
            {
                if (!DataToml_ParseInt(value, &rules.ai_aggro_range_tiles))
                {
                    fclose(file);
                    DataToml_SetError(error, error_cap, "rules:%d invalid int", line_no);
                    return false;
                }
                required.ai_aggro_range_tiles = true;
            }
            else
            {
                fclose(file);
                DataToml_SetError(error, error_cap, "rules:%d unknown key '%s'", line_no, key);
                return false;
            }
        }
        else if (section == TOML_SECTION_AGE_UP)
        {
            int *age2 = &rules.age_up_cost_by_age[PLAYER_AGE_1].food;
            int *age3 = &rules.age_up_cost_by_age[PLAYER_AGE_2].food;
            int *age4 = &rules.age_up_cost_by_age[PLAYER_AGE_3].food;
            (void)age2;
            (void)age3;
            (void)age4;

            if (strcmp(key, "time_seconds") == 0)
            {
                if (!DataToml_ParseFloat(value, &rules.age_up_time_seconds))
                {
                    fclose(file);
                    DataToml_SetError(error, error_cap, "rules:%d invalid float", line_no);
                    return false;
                }
                required.age_up_time_seconds = true;
            }
            else if (strcmp(key, "age2_food") == 0)
            {
                if (!DataToml_ParseInt(value, &rules.age_up_cost_by_age[PLAYER_AGE_1].food))
                {
                    fclose(file);
                    DataToml_SetError(error, error_cap, "rules:%d invalid int", line_no);
                    return false;
                }
                required.age2_food = true;
            }
            else if (strcmp(key, "age2_wood") == 0)
            {
                if (!DataToml_ParseInt(value, &rules.age_up_cost_by_age[PLAYER_AGE_1].wood))
                {
                    fclose(file);
                    DataToml_SetError(error, error_cap, "rules:%d invalid int", line_no);
                    return false;
                }
                required.age2_wood = true;
            }
            else if (strcmp(key, "age2_stone") == 0)
            {
                if (!DataToml_ParseInt(value, &rules.age_up_cost_by_age[PLAYER_AGE_1].stone))
                {
                    fclose(file);
                    DataToml_SetError(error, error_cap, "rules:%d invalid int", line_no);
                    return false;
                }
                required.age2_stone = true;
            }
            else if (strcmp(key, "age2_gold") == 0)
            {
                if (!DataToml_ParseInt(value, &rules.age_up_cost_by_age[PLAYER_AGE_1].gold))
                {
                    fclose(file);
                    DataToml_SetError(error, error_cap, "rules:%d invalid int", line_no);
                    return false;
                }
                required.age2_gold = true;
            }
            else if (strcmp(key, "age3_food") == 0)
            {
                if (!DataToml_ParseInt(value, &rules.age_up_cost_by_age[PLAYER_AGE_2].food))
                {
                    fclose(file);
                    DataToml_SetError(error, error_cap, "rules:%d invalid int", line_no);
                    return false;
                }
                required.age3_food = true;
            }
            else if (strcmp(key, "age3_wood") == 0)
            {
                if (!DataToml_ParseInt(value, &rules.age_up_cost_by_age[PLAYER_AGE_2].wood))
                {
                    fclose(file);
                    DataToml_SetError(error, error_cap, "rules:%d invalid int", line_no);
                    return false;
                }
                required.age3_wood = true;
            }
            else if (strcmp(key, "age3_stone") == 0)
            {
                if (!DataToml_ParseInt(value, &rules.age_up_cost_by_age[PLAYER_AGE_2].stone))
                {
                    fclose(file);
                    DataToml_SetError(error, error_cap, "rules:%d invalid int", line_no);
                    return false;
                }
                required.age3_stone = true;
            }
            else if (strcmp(key, "age3_gold") == 0)
            {
                if (!DataToml_ParseInt(value, &rules.age_up_cost_by_age[PLAYER_AGE_2].gold))
                {
                    fclose(file);
                    DataToml_SetError(error, error_cap, "rules:%d invalid int", line_no);
                    return false;
                }
                required.age3_gold = true;
            }
            else if (strcmp(key, "age4_food") == 0)
            {
                if (!DataToml_ParseInt(value, &rules.age_up_cost_by_age[PLAYER_AGE_3].food))
                {
                    fclose(file);
                    DataToml_SetError(error, error_cap, "rules:%d invalid int", line_no);
                    return false;
                }
                required.age4_food = true;
            }
            else if (strcmp(key, "age4_wood") == 0)
            {
                if (!DataToml_ParseInt(value, &rules.age_up_cost_by_age[PLAYER_AGE_3].wood))
                {
                    fclose(file);
                    DataToml_SetError(error, error_cap, "rules:%d invalid int", line_no);
                    return false;
                }
                required.age4_wood = true;
            }
            else if (strcmp(key, "age4_stone") == 0)
            {
                if (!DataToml_ParseInt(value, &rules.age_up_cost_by_age[PLAYER_AGE_3].stone))
                {
                    fclose(file);
                    DataToml_SetError(error, error_cap, "rules:%d invalid int", line_no);
                    return false;
                }
                required.age4_stone = true;
            }
            else if (strcmp(key, "age4_gold") == 0)
            {
                if (!DataToml_ParseInt(value, &rules.age_up_cost_by_age[PLAYER_AGE_3].gold))
                {
                    fclose(file);
                    DataToml_SetError(error, error_cap, "rules:%d invalid int", line_no);
                    return false;
                }
                required.age4_gold = true;
            }
            else
            {
                fclose(file);
                DataToml_SetError(error, error_cap, "rules:%d unknown key '%s'", line_no, key);
                return false;
            }
        }
        else
        {
            fclose(file);
            DataToml_SetError(error, error_cap, "rules:%d key outside section", line_no);
            return false;
        }
    }

    fclose(file);

    if (!required.fixed_dt_seconds || !required.max_frame_seconds || !required.max_steps_per_frame ||
        !required.unit_carry_capacity || !required.gather_food || !required.gather_wood ||
        !required.gather_stone || !required.gather_gold || !required.ai_aggro_range_tiles ||
        !required.age_up_time_seconds || !required.age2_food || !required.age2_wood ||
        !required.age2_stone || !required.age2_gold || !required.age3_food ||
        !required.age3_wood || !required.age3_stone || !required.age3_gold ||
        !required.age4_food || !required.age4_wood || !required.age4_stone ||
        !required.age4_gold)
    {
        DataToml_SetError(error, error_cap, "rules: missing required keys");
        return false;
    }

    catalog->rules = rules;
    catalog->has_rules = true;
    return true;
}

static void DataToml_SetError(char *error, int error_cap, const char *fmt, ...)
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

static char *DataToml_Trim(char *text)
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

static bool DataToml_ParseInt(const char *text, int *out_value)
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

static bool DataToml_ParseFloat(const char *text, float *out_value)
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

static bool DataToml_ParseSection(const char *text, TomlSection *out_section)
{
    if (!text || !out_section)
    {
        return false;
    }

    size_t len = strlen(text);
    if (len < 3 || text[0] != '[' || text[len - 1] != ']')
    {
        return false;
    }

    if (strcmp(text, "[simulation]") == 0)
    {
        *out_section = TOML_SECTION_SIMULATION;
        return true;
    }
    if (strcmp(text, "[economy]") == 0)
    {
        *out_section = TOML_SECTION_ECONOMY;
        return true;
    }
    if (strcmp(text, "[ai]") == 0)
    {
        *out_section = TOML_SECTION_AI;
        return true;
    }
    if (strcmp(text, "[age_up]") == 0)
    {
        *out_section = TOML_SECTION_AGE_UP;
        return true;
    }

    return false;
}
